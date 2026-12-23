# 100 · Kestrel field tests and qualification

[Charter](95-KESTREL.md) · [Flight model](96-KESTREL-FLIGHT.md) · [Workshop and tow](97-KESTREL-ENGINEERING.md) · [Integration](98-KESTREL-INTEGRATION.md) · [First Flight](99-KESTREL-01-FIRST-FLIGHT.md) · **Field tests** · [Launch prompts](101-KESTREL-LAUNCH.md)

**Test plan. All cases begin NOT RUN.** Record results against an immutable revision. Use PASS, FAIL, NOT RUN or OWNER ACCEPTED LIMITATION with scope and evidence. Keep numerical checks, editor play, integrated ordinary play, packaged smoke, network coverage and human acceptance separate.

## Field card for First Flight

Walk to the meadow with the wing folded. Mark a starting stride and the first patch of grass where the boots land. Repeat the jump with a fresh deploy request. Climb to the lip. Once the wing loads, steer toward the pale trees. Walk back, launch again and choose the other bank. Have a companion stand by the far clearing and describe what they saw. If either route fails, keep the failed run.

For comparisons pin the level, starting pose, approach speed, input sequence, carried mass, weather, simulation settings and build. Capture several matched runs and report individual outcomes and spread. Measure horizontal displacement separately from path length. Time from loss of footing to first supported contact. Record opening loss from request to effective load and distinguish contact from the end of the runout.

**Proposed initial gameplay thresholds.** Tune openly after the first real baseline. In calm air from a normal standing jump on level ground, aim for at most one additional meter of reach and 0.25 s additional airtime over the same jump without deployment. From a suitable drop, aim for at least five seconds of loaded, steerable flight and two intentional landing areas separated by at least one open wingspan. Use the same stock configuration. Report the actual terrain drop, margins, failures and controls. An unsuitable ridge is a route finding, never a license to add launch energy.

| ID | Run | Evidence required |
| --- | --- | --- |
| F01 | Level ground, standing and running, with and without opening | Compare distance and airtime. Repeat deployment attempts and check jump height, horizontal speed and energy for ratcheting |
| F02 | Same ridge, stowed, early and late opening | Trace time, height, speed, opening fraction and swept clearance. Account for height lost before the cloth loads |
| F03 | Two destinations, dive, bank, flare and deliberate miss | Record both approaches and touchdown locations. Include one unassisted walk away and an early flare that loses speed |
| F04 | Look sideways, change view, reduced motion, controls remapped, focus lost | Course stays pilot-controlled. Show approach visibility, clean input recovery, keyboard and controller coverage separately |
| F05 | Low lintel, side obstruction, rotating tip, steep ground, shallow and deep water, boundary | Check for tunneling, phantom footing, submerged flight or a stranded state. Show the next ordinary action |
| F06 | Fold, reopen, cancel during opening, old save, midair save, rejoin and feature disabled | One rig and one movement owner throughout. Show valid recovery and equipment restoration |
| F07 | Host flies, client flies, observer arrives late, delayed input, packet loss and disconnect | Compare acceptance, correction distance, touchdown, animation phase and stale intent handling. State actual connection type |
| F08 | Crest reveal, sudden 180° look, bank reversal and rapid descent over trees | Check collision readiness, visual continuity and cost from both directions. Compare with the same world traversed on foot |

## Numerical checks before claiming a flight model

- Use [the force fixture](96-KESTREL-FLIGHT.md) at rest, matched wind, double speed, reversed flow, nearly spanwise flow and invalid input. Check finite outputs, drag opposing relative velocity and lift perpendicular to it. Mirror bank input and check the turn sign.
- Run at 30, 60 and 120 rendered frames per second with the same input timestamps and substep policy. Include a hitch. Compare settled glide ratio, energy residual, heading, time aloft and landing dispersion. Publish chosen tolerances before evaluating. Halve the integration step to distinguish truncation error from a bad force.
- Log a calm unpowered pitch cycle, a wind-assisted climb and a tow separately. For each climb identify the energy source. A repeated calm cycle that finishes higher at equal speed with no external work fails.
- Separate best range from minimum sink. Sweep steady trims, plot horizontal distance per height lost and vertical speed against airspeed. Retain the inefficient points and stall boundary. Do not infer either optimum from one scenic run.

## Evidence for later missions

| Mission | Positive run | Falsifying comparison |
| --- | --- | --- |
| K02 | Recover after high incidence with room | Same speed, different incidence. Repeat too low to recover and check for hidden altitude rescue |
| K03 | Follow a windward ridge, center rising air and leave it | Reverse wind, exit the core, repeat sheltered and compare identical flight inputs on low and high visuals |
| K04 | Watch slack vanish, hear tension build, bank and land | Mute audio, reduce motion, inspect the other view and a remote observer. Check cues, clipping and temporal trails |
| K05 | Swap matched parts, fly, save, reload and restore | Try mismatched cloth, a stale edit and the original rig. Require reversible measured behavior and no lost parts |
| K06 | Demonstrate line release, a weak tow and a successful powered launch | Remove input power and stored energy, jam, revoke from either side, disconnect and replay an old grant |
| K07 | Navigate unfamiliar ridges, a lake outlet, forest, coast and alternate return | Try a blocked meadow, split the party, change weather, revise a structure and approach from behind the camera |

## Cost and continuity

Use [Living Lens qualification](29-LIVING-LENS-QUALIFICATION.md). Pin hardware, settings, actual resolution, route, warm or cold state and capture duration. Separate ground baseline, equipped but folded, open flight, high reveal and descent. Repeat the same flight path when comparing optimizations. A walking baseline alone cannot isolate airborne rendering cost.

Record median and p95/p99 frame time, game/render/GPU cost where available, flight and air sample time, sweeps, substeps, memory peaks, streaming stalls and visible fallback duration. Track physical readiness misses, late obstacles, network traffic and corrections. Report unavailable counters. Any missed required collision or view-dependent physics fails the affected case regardless of frame rate. Show time-ordered gameplay around the worst frame and fastest bank.

## Compact handoff

Give the revision and activation path, route, bindings, observations by ID, expected versus actual numbers and units, coverage and omissions, performance delta, evidence location, dependencies, rollback and next concrete action. Follow [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) for the player-facing build note. Respect [guide 44](44-PRODUCTIVE-EXECUTION.md) after the return.

## K03 · Atmospheric evidence

Carry F01–08 forward. Add [Living Air LA01–10](Weatherglass/Living-Air/Qualification.md), especially source removal, reversal, controlled turns, a thermal exit and a slope-normal landing comparison. Record actual auto-centering and pitch-hold state. Do not count a high starting speed, survey relocation or shore recovery as evidence of sustained soaring from an ordinary start.
