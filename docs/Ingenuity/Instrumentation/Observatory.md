# The workshop observatory

[Instrumentation and Control](README.md) · [Signals and control](Signals-and-Control.md) · [Forecasting](../../Weatherglass/Forecasting.md)

The workshop overlooks the water. A pen draws pressure on a turning drum. A relay clicks, the upstream lamp comes on and a second pen begins climbing. The sky above the workshop is still blue. Can the players tell whether to open the spillway?

## A network built one useful site at a time

| Site | Place and measure | Decision |
| --- | --- | --- |
| Homestead | Shielded air sensor, barograph, rooftop vane, rain collector clear of eaves | Is the weather changing here? |
| Mountain pass | Exposed mast, gust logger, temperature and repeater | Is the ridge suitable for a glide? |
| Headwaters | Rain gauge, surveyed stage and flow station | Is a downstream crossing likely to rise? |
| Forest | Paired crown and understory sensors, soil moisture and leaf wetness | Where is a quiet campsite or useful windbreak? |
| Farm | Frost, soil and solar measurements | Irrigate, vent or protect plants? |
| Coastal light and offshore buoy | Wind, wave period, height and direction | Choose a sheltered route or delay departure? |
| Aboard Robin | Masthead vane, compass, heel, speed, depth, pressure and portable receiver | Trim, reef, turn for home or shelter in a cove? |

A starter station comes assembled. Open it to see the actual mast, base, bearings, vane, cups, shield, collector, power supply, recorder and link where fitted. A basic direct-reading device may need no power. A clockwork drum needs winding. An unattended powered station needs a real supply such as solar, wind, a waterwheel generator, a cable or stored energy. Show demand, charge, duty cycle and expected runtime.

## Ways a reading gets home

1. **On site.** Read a dial, inspect a sight glass or retrieve an annotated chart by hand. Preserve the measurement time even on a later visit.
2. **Local connection.** Use a shaft, line, tube, electrical loop or compatible data bus. Account for actual route, drag, burden, port limits and disconnection.
3. **Radio.** Pair authorized station, channel and receiver. Model a declared approximation for range, height, obstruction, interference, update interval and energy per report. Show why a location is marginal. A repeater extends a working route only while supplied.
4. **Workshop and portable receiver.** Select a feed once, fan it out to gauges, recording, alerts and authorized forecast inputs. Multiple screens do not create additional observations. A portable receiver uses its own coverage.

Use stable station, channel, epoch and sequence IDs. Bound queues, retry counts and relay hops. Suppress duplicates and loops. Prefer fresh data for control. Recovered historical packets can fill chart gaps using original timestamps but cannot re-trigger a gate, backdate a forecast or extend a live timer. Expired packets remain visibly stale. If the station loses power, remote observers can infer a missed heartbeat, not its exact cause without independent evidence.

### The room itself

Provide a wall map with discovered station sites, a large directional dial, a pressure drum, thermometers, mechanical rain counter, river staff repeater, lamps, alarm bell, distribution board and radio. Needles move with the indicated value and their mechanism. Pens travel with real measurements. A jammed pen, exhausted paper roll or stopped clock affects that recorder only. Keep optional consumables relaxed in the default preset.

Use brass, timber, ink, ticks and legible labels. Components respond with actual clicks, hum and motion. Let players silence the bell without clearing the alarm. Add readable focus views, tactile and visual equivalents, symbols as well as color, text summaries, high contrast and reduced motion. A journal can show the same trace without making close-up dial reading mandatory. Highlight the selected path and its last healthy node.

## Aboard Robin

Define velocity against the same world reference at the same instant. The apparent air vector is `air velocity − masthead velocity`. For a rigid mast include hull translation and `angular velocity × offset from reference point`. Transform into boat axes for a relative angle. A vane reports the direction the air comes **from**. Recover ground-referenced true air by adding masthead ground velocity. Speed through water alone needs a current correction. Label water-relative results when ground reference is unavailable.

Test with air moving east at 8 m/s and a mast moving east at 3 m/s. The instrument feels 5 m/s from the west. Reverse the boat velocity for 11 m/s. At equal velocities show calm and indeterminate direction. Repeat during heel and turning. Keep forward speed, leeway, course, heading, over-ground motion and water current distinct. Telltales and sail forces use local apparent flow. Basic automatic trim remains available.

A warning from the coast can reach the receiver while the boat is in sunshine. Compare onboard pressure, forecast age and the visible horizon. A forecast offers a choice. It never forces a turn, fabricates wave height or guarantees the passage.

## Authority, continuity and cost

- The authority validates placement, wiring, configuration, route edits, access and commands against current part and topology revisions. Distinguish permission to read, share, edit, acknowledge, operate or override. A guest allowed to view a station cannot open the gate. Reject stale commands after ownership changes.
- Persist installation and route IDs, mount history, calibration, physical state, energy, clock phase, response lag, wet collector residue, last sequence, pending samples, timers, latches, actuator feedback, rolling windows and records. Save a coherent revision across weather, water and engineering. Migrate old versions, quarantine unresolved links and never duplicate devices on rejoin.
- Use fixed physical steps, scheduled sampling, event-driven quiet channels and bounded rollups. A 10 Hz station produces 864,000 observations per simulated day per channel. Retain a short ring and compact older intervals, preserving counts, extrema, integrated amounts and selected events. Preserve the exact samples required by live controls.
- Dormant stations keep accounting for energy, weather history and threshold crossings. Use validated interval solutions or replay relevant events. If forcing is unavailable, mark a gap and take the configured conservative action. Rendering fewer needles cannot alter flood protection. Compare awake and dormant traces and state at reactivation.
- Record CPU, frame tails, memory, save size and network bytes for one, ten and one hundred stations, including a relay outage and growing history. These are test sizes, not capacity promises. Aggregate display traffic and defer optional forecasting before compromising the authoritative control step.

## Field trials

| Trial | Player action | Required evidence |
| --- | --- | --- |
| A · Quiet wire | Read a protected and exposed mast, then remove a lead during calm. | Healthy 4 mA versus broken loop. Restore one branch without losing the other. |
| B · High water | Route upstream rain to a channel. Arm a mechanical gate, then repeat unarmed. | Water and energy ledgers, causal delay, latch and gate travel. Clearly label any finite fixture. |
| C · A missed report | Disable a repeater while the upstream logger remains powered. Restore it after the warning threshold has passed. | Age, gap, historical backfill, no duplicate tip count or replayed actuator command. |
| D · A working mill | Inject a short gust, sustained gust and safe interval into a loaded machine. Save during the dwell. | Compare uninterrupted and resumed trip, brake, recovery, shaft work and actuator consumption. |
| E · Shared observatory | Let a second player read the gauge, revoke control, change worlds and reconnect. | Authorized data only, no cross-world records, identical measurements at matching times. |
| F · The voyage | Leave shelter, turn the boat, cross a coverage boundary and return. | Reference-frame calculations, wind indication, last reception time and restored link. |
| G · The storm that missed | Record a likely storm that tracks away. Compare local and upstream forecasts. | Original issue retained, actual outcome scored, no weather manipulation or retroactive edits. |

For each return give exact revision, map, controls, wiring or assembly, expected and observed traces, evidence class, performance, failure cases and remaining gaps. Separate portable tests from ordinary packaged play and owner acceptance. Reuse the [storm walk](../../Weatherglass/Approaching-Storm.md) for joint trials.

## LA06 · From tower to wing

Time a gust past a crown, tower and sail while a pilot crosses above. Disconnect the tower halfway through. Preserve capture history, show loss of signal at the receiver and confirm local machinery follows its fail-safe policy. No change to physical wind follows from losing a radio.

[Living Air · field tests](../../Weatherglass/Living-Air/Qualification.md)
