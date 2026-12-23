# Signals, recorders and control

[Instrumentation and Control](README.md) · [Sensor catalogue](Instruments.md) · [Field trials](Observatory.md)

This is a design for simulated machinery. The numerical examples are game fixtures. Every physical action must draw on an available source of energy, including passive mechanisms. A forecast, contact or signal conveys information. A load still needs a drive.

## Ports the player can see

| Port | Installation rule | Failure the player can diagnose |
| --- | --- | --- |
| Mechanical | Match motion, axis, travel, support and available force. Include friction, stops, spring return and loading. | A stuck float, slack cable, reversed lever or jammed pen |
| Contact | Specify normally open or closed, ratings and state on loss. A dry contact switches a supplied path. | Open switch versus broken wire may require a test point or end-of-line monitor. |
| Analog voltage | Declare range, reference, polarity, source impedance and receiver loading. Allow compatible parallel receivers. | Floating reference, overload or clipped indication |
| Current loop | Declare supply, transmitter type, direction, compliance and series burden. Require a compatible splitter for independent loops. | Open path, insufficient headroom or meter inserted in the wrong branch |
| Pulse or encoder | Define edge, scale, direction, counter width, epoch and debounce. | Missed, duplicated or reversed counts |
| Digital or telemetry | Carry type, unit, frame, quality, sequence, timestamp and authorization. Match protocol and bus limits. | Stale packet, conflicting address, incompatible quantity or lost link |
| Power and actuator | Match voltage/current, pressure/flow or torque/speed to the actual load and return path. | A relay clicks but an unpowered motor does not move. |

Keep branching terminals and real routed cable, rope, tube or linkage geometry. Enforce compatibility per connection. A node with multiple valid leads remains legal. Preview affected segments, loads and dependent consumers during edits. Removing a part detaches its incident connections and leaves unrelated branches intact. Undo restores one coherent topology if still valid. Never require the player to dismantle a whole board to replace one gauge.

## Worked instrument · 4–20 mA wind transmitter

Use a linear span of 0–50 m/s. Let the easy preset choose matching parts and scales. In detailed view show the following conversion and its limits.

- In range, `I_mA = 4 + 16 × v / 50`. Recover `v = (I_mA - 4) × 50 / 16`.
- With a 250 Ω receiving resistor, `V = (I_mA / 1000) × 250`. Match a 1–5 V meter.
- At 20 mA the resistor drops 5 V and dissipates 0.1 W. A simulated 24 V supply and a transmitter requiring 12 V leave 7 V at full scale for wiring and other series drops. Check available voltage at the actual current. Do not silently output an impossible reading.

| Wind m/s | Current mA | Receiver V |
| ---: | ---: | ---: |
| 0 | 4.0 | 1.0 |
| 5 | 5.6 | 1.4 |
| 10 | 7.2 | 1.8 |
| 20 | 10.4 | 2.6 |
| 30 | 13.6 | 3.4 |
| 50 | 20.0 | 5.0 |

At true calm, the powered circuit still carries 4 mA. An open path at 0 mA is a fault. Do not apply the inverse outside valid range. Above rated speed show saturation and overrange where supported. A receiver that sees only an endpoint cannot infer the exact input or distinguish saturation without additional diagnostics. Show only what that installed device can know.

## Processing blocks

Expose selectors, scaling, summation of compatible quantities, inversion, calibration, min/max, rolling average, low-pass filter, derivative, integrator, counter, comparator, hysteresis, delay, debounce, latch, relay, manual selector, recorder and controller. Allow a readable parameter card for simple assemblies. Reserve more advanced feedback control for independently qualified loads.

- **Time.** Sample using simulation time. A 10 Hz instrument, three-second display average and ten-minute peak can share one input. Label the true averaging interval and partial windows. Preserve extrema before decimation. A zero elapsed interval cannot yield a derivative.
- **Order.** Sample the last committed physical state, advance instrument and link state, evaluate a stable controller snapshot, submit bounded intents, solve accepted work and report position or load on the next observation. Bound feedback cycles explicitly. Never recurse until a desired outcome appears.
- **History.** Store raw versus derived channels separately with source, version and timing. A controller working from a filtered channel declares that choice. Mark skipped data and never count stale repeats toward a dwell interval.
- **Faults.** Each controller defines startup, dropout, loss of supply, invalid input, stale data, manual override, reset and restart. Show requested, accepted and achieved states separately. A controller cannot release a jam by changing a Boolean.

## Worked protection circuit · a working windmill

Connect an exposed pickup to a comparator and timer, pitch actuator, brake, end stops, shaft pickup and warning lamp. Use an actual loaded rotor. Start with a known power source. A governor or spring return is a physical alternative. The following thresholds illustrate one game assembly.

| State | Transition and visible behavior |
| --- | --- |
| Running | Above 18 m/s continuously for 5 simulated seconds requests feathering. A shorter gust clears the timer. |
| Feathering | Drive the blades toward low load. Use measured pitch and rotor speed to apply the configured brake within its limits. Show travel and any rejected action. |
| Protected | Illuminate the indicator when supplied. Retain the trip through 12–18 m/s. Below 12 m/s continuously for 60 seconds permits recovery only with valid readings and satisfied interlocks. |
| Recovering | Release and confirm the brake, then restore pitch gradually. Recheck speed and drive limits. Renewed trouble cancels restart. |
| Fault or override | If measurements expire, inhibit automatic restart, request the configured protective action and show the cause. A failed actuator stays failed. A powered brake needs power. Latch unresolved faults for inspection. |

Use strict comparisons at 18 and 12. Equality breaks the corresponding continuous timer. Reload conserves elapsed valid dwell and actuator travel. A gap with unknown wind cannot complete either timer. A convenience controller instantiates these same editable parts. This is a reusable pattern for a pump, flood warning or ventilation fan.

## The powerless spillway

Water raises a float, taking up slack and turning a lever. The lever releases a latch. A **previously raised counterweight** supplies gate motion through a drum. Flow follows the accepted opening and head. Require real force, travel and clearance. The float cannot repeatedly lift its own counterweight for free. Show how to rewind it by hand or drive a reset with available power. A jam, empty channel, severed line or unarmed latch has a visible result. A separate contact may ring a supplied alarm.

## More things to make

| Observation | Possible action | Feedback |
| --- | --- | --- |
| Rain or excess humidity | Close skylight or run greenhouse ventilation | Window position, motor current and humidity trend |
| Dry soil and sufficient reservoir level | Irrigate until the upper moisture threshold | Delivered volume and soil response |
| Rising basement water | Start pump with a lower stop threshold | Outlet flow, level and dry-run interlock |
| Frost or accumulating snow load | Enable available heating | Temperature, remaining load and consumed energy |
| Changing wind or sunlight | Yaw a turbine or aim a solar panel | Position limits and net generation after actuator cost |
| Low battery charge | Request an auxiliary generator | Actual charge rate, fuel or other available drive |
| Lightning or a forecast warning | Ring a bell or suggest stowing canvas | Acknowledgment and local measured limits |

### Proof before promotion

Test incompatible ports, multiple receivers, insufficient supply, broken reference, noisy threshold, pulse duplication, counter wrap, stuck switch, stalled actuator, dead battery, conflicting owners and stale commands. Show real motion, useful work, losses, diagnostics and recovery. Verify automatic and hand-built variants against the same traces. A lamp driven directly by a scenario script cannot qualify an assembled controller.
