# 112 · Under Sail qualification

[Under Sail](106-DRIFTWOOD-II.md) · [Dynamics](108-UNDER-SAIL-DYNAMICS.md) · [First Voyage](113-UNDER-SAIL-FIRST-VOYAGE.md)

## What is known

Source baseline [ce02ae559](https://github.com/Kgray44/The-Unwritten-Lands/tree/ce02ae5592b303178172d13d325e3f020dd7ea56). [Hydrostatics.h](../Source/UnwrittenLands/Driftwood/Hydrostatics.h) includes a 1.65 m² flat-plate lug, point-relative air and two lateral underwater forces inside the raised-rig path. [Dugout.cpp](../Source/UnwrittenLands/Driftwood/Dugout.cpp) guards heel magnitude above 0.53 rad and trim above 0.35 rad. [Landing.cpp](../Source/UnwrittenLands/Driftwood/Landing.cpp) maps keypad 0 to hoist, 7/9 to trim, 4/6 to helm and 5 to center. Recheck live bindings and availability in the target build.

**Prior observation · isolated C++ only.** The research probe used the same header blobs as this baseline, Hydrostatics `99fcfd468a19d71ba0cf3e14e32ea34ac59b4066` and CedarLines `d9fd15aae06cbd037a16adc994df976c91f257ae`. No Unreal world, input, networking, actor recovery or packaged play was involved. The temporary harness was exploratory. The recipe below permits an independent repeat.

1. Use a default Driftwood Hull, count 1, 42 kg shell and 76 kg rider mass. Zero the State, place keel Z at negative loaded draft. Start at rest on heading +X, Y starboard. Use two default inactive strokes with no additional pose-weight moment and two default dry blade samples.
2. Fill all 12 water contacts with wet true, surface 0 m, bed −10 m, normal +Z, zero current and constant air. Wind from port is (0, +knots × 1852/3600, 0) m/s. Use a raised rig, centered helm and fixed signed sheet angle in radians. Reset completely between rows.
3. Call `Driftwood::advance` for 5 s at 1/120 s. Repeat at 1/60 s. Allow yaw and translation. Report world X displacement along the **initial** heading, Y displacement, peak absolute heel and first guard crossing. Stop at the guard. A signed sheet in this legacy fixture sets chord angle directly.

| Air and sheet | Initial X sail force | X at 5 s | Peak heel or stop at 120 Hz |
|---|---:|---:|---:|
| Calm, +0.55 | 0 N | 0 m | 0° |
| Port 10 kn, −0.80 | +19.38 N | +1.736 m | 9.44° |
| Port 10 kn, +0.80 | −19.38 N | −1.495 m | 8.11° |
| Port 10 kn, 0 | ≈0 N | −0.008 m | 15.71° |
| Starboard 10 kn, +0.80 | +19.38 N | +1.736 m | 9.44° |
| Port 15 kn, −0.80 | +43.61 N | Outside model range | 0.53 rad exceeded at 2.225 s |

The favorable port case reached +1.739 m at 60 Hz. At 120 Hz it also moved 0.926 m sideways and yawed 17.48°. The mirrored case reverses those latter signs. The 15 kn case reached the guard at 2.217 s at 60 Hz. This is a warning about model range under a specific abrupt load. It establishes neither a capsize speed nor a reliable operating limit. Never tune the new sloop to match these numbers.

**New sloop, all integrated tests and all owner judgments below — NOT RUN.** Treat every numerical target as provisional. Record baseline, tolerance, actual result and rationale for changes. A boat that completes the route with implausible handling still needs work.

## Repeatable experiments

| ID | Setup | Evidence and failure condition |
|---|---|---|
| US01 | Repeat the probe, then repeat the protected canoe outing with paddle only and with lug | Preserve boarding, mirrored strokes, side transfer restrictions, coast, safe exit and recovery. Isolate input versus simulation differences |
| US02 | Sloop empty, solo, pair, asymmetric cargo, board up/down in still water | Measure draft and loaded centroid. Aim for displaced mass error below 1% at settled equilibrium. Reject unforced drift, water entry or ground penetration |
| US03 | Release from ±5°, ±10° and a wider verified heel range, then move a known mass | Capture GZ, restoring direction, decay, deck immersion and downflooding margin. Cross-check torque analytically |
| US04 | Tow bare hull at prescribed speeds, then board, then rudder. Repeat under bare poles with current | Measure drag, leeway, steerage, stall and reverse response. No turn at rest in still water and no drag in co-moving uniform water |
| US05 | Mirror wind and all asymmetric controls and loads. Compare 60/120 Hz and selected 240 Hz reference runs | Compare speed, heel and signed yaw, drift and moment. Investigate over 2% steady-speed or 1° heel disagreement. Use absolute tolerances near zero |
| US06 | Close reach, beam reach, broad reach, run, head to wind, eased, over-trimmed and backed jib | Record forces and yarn direction. No sustained direct windward drive from rest in still water. Correct trim should recover useful drive |
| US07 | Repeat healthy and intentionally slow tacks on both sides, controlled gybe, failed tack and assisted recovery | Record lost speed, minimum speed, recovery time, boom clearance, crew and line sequence. No artificial impulse or forced yaw |
| US08 | Same gust with fixed trim, hike, ease and reef. Approach higher loads incrementally | Chart arrival, heeling moment, peak roll and recovery. Confirm the assistance acts through controls before leaving the validated envelope |
| US09 | Exposed and lee routes with a fixed seed, then reverse prevailing wind | Compare texture, wind probe, apparent wind, velocity made good and route time. Shadow must move with the wind setup |
| US10 | Calm departure, shoal, submerged rock, branch, moving dock approach, missed landing and return | Check depth, swept rig, kick-up, low-speed authority and safe abort. No forced swim or clipped mast |
| US11 | Direct and multi-part tackle, wet/dry material and loaded release | Reconcile work, payout, torque, slack, attachment reactions and energy losses against [109](109-UNDER-SAIL-RIGGING.md) |
| US12 | Host and remote rider swap roles mid-turn. Inject latency, stale commands, disconnect and rejoin | Compare timestamped outcomes, access and seat generations, duplicate impulses, abandoned controls and view recovery |
| US13 | Save moored, afloat and with alternate rig. Reload after removing one support in a disposable world | Preserve IDs, contents, compatible parts and voluntary re-entry. No orphan tether, duplicated inventory or lost boat |
| US14 | Capture a gust and tack in both views, shore and client, low sun, overcast and rain | Check cloth, hands, telltales, ropes, waterline, splash, shadow and sound timing. Inspect consecutive frames for blur or popping |
| US15 | Later high-angle, planing and capsize trials in isolated water | Check lift transition, loss of stability, flooding model, righting, reboarding and accessible fallback before enabling these states |

## Draw a polar that can be trusted

Start with flat deep water, no current, known loading and a constant wind measured at a declared reference height. Sweep true wind from 0° through 180° in 10° increments on each tack, refining near the no-go boundary and best upwind and downwind progress. Begin at 4, 8 and 12 kn only where the particular rig has a qualified envelope. Add stronger conditions separately. Keep wind reference, reef, trim strategy, board, crew and control policy in every row.

Use a bounded real helm controller to hold heading. Record failed headings and unstable runs as such. Never pin orientation to manufacture a polar. As a starting convergence rule compare successive 10 s windows for mean speed change under 0.05 m/s and mean heel change under 1° with heading within 3° of target. Cap a trial at 90 s and retain the transient. Repeat with different starting speeds to expose hysteresis.

Plot speed through water versus true wind angle and track leeway separately. Compute windward VMG by projecting velocity through water on the upwind unit vector. Compute route VMG from ground velocity toward the destination. Only use a defined transport estimate to separate current from ground speed. Label unknown terms. Compare independent measurements for boats of similar size and rig when available, documenting sea state and loading. Do not fabricate a real reference polar.

## Player and release evidence

- Give an unfamiliar player a prepared dock, **Explore** and a visible destination without coaching. Record departure time, wrong inputs, stops, requests for help, success returning, and whether they predicted a gust. Collect several first attempts, including keyboard without keypad and controller.
- Ask an experienced sailor to repeat the route with reduced assistance. Ask where pressure vanished, whether inertia carried the tack, how the helm loaded, what felt wrong and whether small trim changes mattered. Record owner judgment separately.
- Run [the integration cost comparison](111-UNDER-SAIL-INTEGRATION.md). Log revision, world seed, weather, frame and physics timing, input method, rig, crew, path, captured video and rollback. Separate portable, Editor, packaged Windows, network and owner evidence. Use PASS, FAIL, NOT RUN or OWNER ACCEPTED LIMITATION with the scope stated. A successful compile is only a compile.
