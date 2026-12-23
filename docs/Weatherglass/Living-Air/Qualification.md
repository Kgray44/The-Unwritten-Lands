# The rising ridge · Flight Lab and field qualification

[Living Air](README.md) · [Soaring](Soaring.md) · [The Approaching Storm](../Approaching-Storm.md) · [Kestrel field card](../../100-KESTREL-QUALIFICATION.md) · [Shared playtests](../../SHARED-PLAYTESTS.md)

**Status at adoption.** Shared native LA01–10 acceptance is open. Record PASS, FAIL, NOT RUN or an explicit owner-accepted limitation for each environment. Keep source review, portable experiment, editor, packaged play, remote co-op and visual acceptance separate. Record a failure even when the retry succeeds.

## Start with the numbers

The [portable sampler test](../../../Tests/Kestrel/LivingAir.cpp) checks signs, shelter, finite influence, invalid source and physical lookahead. The following additional comparison was run in a temporary MSVC harness on local sources during the 23 December review. It uses [Scenario.h](../../../Source/UnwrittenLands/Kestrel/Scenario.h) and [LivingAir.h](../../../Source/UnwrittenLands/Kestrel/LivingAir.h). The harness was not checked into the project and its local source tree was not pinned to an immutable package. Treat the table as a reproduction target. Establish a pinned regression before setting release thresholds.

- Derive the example Sparrow, set opening to 0.45 s and folding to 1.35 s. Begin already loaded at (0, 0, 35) m above a flat contact plane, velocity (12, 0, −1.7) m/s, initial attitude zero, neutral controls, full assist, ground-course yaw on, density 1.2 kg/m³. Use 60 Hz presentation and independent runs at 120 and 240 Hz physics.
- Sample at the current position each step. Use world 1, weather revision 1, accepted time 100 + elapsed seconds, exposure 1, ground datum 0, heating 1 and no other layers. Horizontal reference (0, 6, 0) m/s with zero gradient for the first control. Supply Y gradient 0.55 for the ridge and reverse Y wind for the lee. This synthetic gradient does not move the flat floor.
- For the thermal comparison remove horizontal wind and gradients. Add one column ID 1 at (55, 0, 0) m, zero drift, birth at zero, lifetime 210 s, radius 46 m, height 70 m and peak 4 m/s. Repeat with heating zero and with no column. Preserve the whole trace, including first contact. Report altitude at 10 s or earlier landing and maximum over the interval.

| Fixture | 120 Hz | 240 Hz | What it isolates |
| --- | ---: | ---: | --- |
| Horizontal only | 19.680 m | 19.680 m | Crosswind descent |
| Facing gradient | 41.940 m | 41.939 m | Initial vertical flow about +2.325 m/s |
| Reverse wind | Ground before 10 s | Ground before 10 s | Initial vertical flow about −2.325 m/s |
| Still air | 16.292 m | 16.300 m | Calm descent |
| Heated column | 39.414 m | 39.434 m | Peak 43.160 m and 43.133 m respectively |
| Same column, heating zero | 16.292 m | 16.300 m | Source removed |

Do not tune the world to these numbers. Inspect force signs, sampled air, deck or ground choice, atmospheric work and convergence before accepting a changed result. For a reverse-wind comparison also log airspeed and the corresponding horizontal-only control. A current test must declare its tolerances, source revision and acceptable drift before execution.

## Extend the existing Flight Lab

Use the [C++ laboratory](../../../Tools/Kestrel/FlightLab.cpp) as the calculation source. Keep the [local interface](../../../Tools/Kestrel/lab.html) and [setup replay](../../../Tests/Kestrel/TestLab.py) compatible. Export versioned inputs, source revision, environment recipe, seed, frame conventions, density, assisted controls, timing, model bounds and CSV or JSON traces. Reject impossible values and unknown required versions visibly. Preserve earlier supported presets. A browser graph must consume the recorded solution.

Offer paired ridge and lee cross-sections, moving thermal plan and elevation views, forest exposure profiles, shelter before and after a wall, gust travel, variable density, crosswind flare and separate air/ground speed. Scrub a common timeline with wind vectors, wing attitude, forces, energy exchange, raw climb, compensation, sink and support. Include calm, failure, clipped and incomplete runs. Show the sample position, units, cadence and terrain datum. A steady playback rate proves no performance claim.

## The ten acceptance cases

| ID | Positive run | Control or interruption | Evidence to keep |
| --- | --- | --- | --- |
| LA01 · Calm | Let the field settle. Compare ordinary and deployed meadow jumps and a still-air ridge descent on one rig. | Freeze forcing, disable heating and wait out inherited waves. Disconnect a sensor separately. | K01 reach and timing deltas, zero versus missing channels, motion and sound after settling |
| LA02 · Ridge | Fly beside a real windward face from repeatable footing. | Same site, time, rig, local horizontal air and inputs with the vertical layer disabled. | Broad gradient, velocity, height, lift and energy over the common interval |
| LA03 · Reversal | Follow a crest into the lee. | Reverse the regional direction and separately fly parallel to the slope. | Signs, shelter, seam continuity and which face retains support |
| LA04 · Sustained soaring | Remain beside a landmark without propulsion. Proposed initial target is ten loaded seconds with nonnegative net height change and no material loss of endpoint airspeed. | Leave the band and repeat with the source removed. | Continuous telemetry, altitude and specific energy, path, bank, usable steering and loss of support |
| LA05 · Thermal | Cross a moving core, circle with it, gain energy and exit. | Miss the core, disable heating, add cloud, revisit at night and after expiry. | Column identity, life, drift, surrounding sink, actual climb versus indicated climb |
| LA06 · Shelter | Record synchronized crown, floor, clearing, lee, mast, sail and rotor samples during one gust. | Edit a wall or tree, reload, then change visual detail only. Break a station link. | Arrival order, lag, revisions, shaft work, valid calm and stale signal, same physical histories across quality |
| LA07 · Work | Reconcile one wind-assisted climb, one tow and one unpowered dive and recovery. | Cycle fold and reopen, reverse loading and replay an accepted input twice. | Signed source work, drag loss, energy residual and deduplication at each boundary |
| LA08 · Landing | Flare onto a dry slope and a moving support where supported. | Same approach without flare, unsuitable early flare, uphill strike, obstruction and shore rescue. | Relative normal and tangential speeds, contact, runout, outcome and first ordinary action afterward |
| LA09 · Continuity | Fly through a cell edge and weather transition at 30, 60, 120 and 165 FPS with fixed inputs. | Inject 249, 250, 251 and 500 ms frames, pause, lose focus, delay a tile and join mid-gust. | Step counts, discarded time, pressure spikes, contact sweeps, state restoration, client corrections and profile costs |
| LA10 · Fly home | Walk from normal spawn to the lip. Reach two intentional dry landing zones at least a deployed span apart. Stow, walk and return. | Deliberately miss, walk back, repeat in both views and control styles, then repeat with a companion. | Landmark directions, uncut journey, failed choice, separate host and client evidence, ordinary save and return |

## Evidence to return

Use a private test profile for forced conditions. Capture exact build and source, world and physical revisions, seed or private reproduction key, settings, starting pose, input timestamps, rig and mass, weather history, tolerances and test duration. Align air, sensor and movement traces by time. Compare positions and approach speeds before attributing a difference to a layer. Keep distribution, individual attempts and failed runs. A teleported survey start proves only flight after placement. A generated platform and injected speed qualify narrower diagnostics.

For the shared outing record the last accepted state, interruption, retry and restart. One player can remain at the mast while the other flies out of range. Reconnect, inspect a delayed observation and verify no extra power, duplicated flight event or private marker. Run the same route with low and high effects, reduced motion, instruments hidden, tone muted and imperial and metric displays. Check legibility in actual movement.

Return normal controls, walking directions, expected sights and sounds, enabled layers, missing consumers, rollback, performance and known limits with [guide 34](../../34-TANGIBLE-PLAYABLE-PROGRESS.md). Only the cases a player can reproduce advance their matching gameplay claims.
