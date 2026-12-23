# Musical machines · A song you can hold

[Cadence](README.md) · [Physical engineering](../45-PHYSICAL-ENGINEERING.md) · [Electroacoustics](../Ingenuity/Audio/Systems.md)

## The first gift

Build a spring-driven music box with a winding key, ratchet, gear reduction, governor, pinned cylinder, tuned comb, sounding board, decorated wooden case and hinged lid. A simple recipe fits a short score automatically. In detailed mode select tine count, note range, cylinder radius, pin rows, winding travel and rate. Play a private simulated preview before spending stock.

**One original calibration phrase.** Use a five-lane comb tuned to C4, D4, E4, G4 and A4. At 120 quarter beats/min in 4/4 make one revolution last four bars. Sixteen beats take eight seconds, so the cylinder turns at 7.5 rpm. Thirty-two eighth-note columns are 11.25° apart. Place pins at these zero-based columns, leaving the others empty.

| Measure | Pin column and note | Listen for |
| --- | --- | --- |
| 1 | 0 C4, 2 E4, 4 G4, 7 A4 | A pickup across the bar |
| 2 | 8 G4, 12 E4, 14 D4 | Room for the tines to ring |
| 3 | 16 C4 and E4, 20 G4, 22 A4 | A simultaneous strike and higher load |
| 4 | 24 G4, 26 E4, 28 D4, 30 C4 | Check the short return to the seam |

The preview marks pin radius, clearance, retrigger time, required torque and unreachable pitches. Offer transpose, slower rotation, another tine or a longer cylinder. Never discard an unplayable event silently. A pinned tine rings and decays. Explain how held notes or a sustain pedal will change before committing a conversion.

Ingenuity advances unwrapped shaft angle under actual drive, losses, governor and load. Emit each supported forward crossing once in the interval **(previous angle, current angle]**, including multiple pins per step and a seam. Initialize at rest just before the starting mark or explicitly emit the first pin once. Key events by machine, program revision, turn, lane and pin. A ratchet prevents reverse playing unless the mechanism supports it. A stall generates no new strikes. The last tine can still decay. Doubling rpm doubles tempo without transposing the comb. Save spring state, turn, phase, engagement and last accepted crossing. Reload beside column 16 without losing or duplicating either attack.

## More ways to program a performance

| Mechanism | Pattern | Physical constraint to expose |
| --- | --- | --- |
| Barrel organ | Peg positions and dwell | Valve opening, air supply and bellows recovery |
| Player piano | Perforated roll lanes and lengths | Roll speed, read head, hammer reset and pedal linkage |
| Drum machine | Adjustable cams and followers | Lift, return spring, strike force and clearance |
| Bell tower | Clock train, release pins and hammers | Clock drift, energy per strike and overlapping ring |
| Electromechanical piano | Note commands, solenoids and keys | Current budget, duty cycle, heat and failed return |
| Orchestra | Shared cues to independently driven machines | Latency, startup, available torque, air and electrical load |

For a tower, allow a pendulum and escapement to keep local time or an explicit Solstice reference to discipline it. Show drift. Across a time skip settle elapsed work, record meaningful events once and start at the current indication. Never sound every missed hour at once. Let the player hear the tower from the harbor through the actual valley.

## The water-powered organ

1. A river drives a waterwheel. Confluence supplies admitted flow and head. A gearbox and crank drive bellows. Ingenuity accounts for load, leakage, air storage and losses. A pressure regulator feeds a wind chest. A key, roll or sequencer opens a valve and the selected rank speaks. Stops choose which ranks are admitted.
2. Inspect wheel torque and speed, reservoir pressure relative to atmosphere, flow demand, valve opening and a playable pressure band. Under low supply let held chords weaken, fail or recover according to the declared voice model. Closing a stop must remove demand. Stored air may sustain the last sound briefly. Lack of a validated pressure model means a labeled fixture, never an invented reading.
3. Design flue pipes by family, effective length, diameter, material, support and tuning slide. For a first ideal cylindrical air column use sound speed c and effective length L. Open at both ends gives **f₁ = c/(2L)**. A stopped pipe gives **f₁ = c/(4L)** with odd ideal modes. Apply end correction and atmosphere only when modeled. Reeds need a different source model. Compare the actual rendered fundamental with the declared approximation.
4. Use support, access and room height from Homestead. Pipes can cross floors. The player can move a rank or open shutters and hear the change through Resonance. Acoustic reflections never drive the waterwheel.

| Open-pipe fixture at 343 m/s | C2 | C3 | C4 | A4 | C5 |
| --- | --- | --- | --- | --- | --- |
| Frequency in Hz | 65.41 | 130.81 | 261.63 | 440 | 523.25 |
| Effective length in m | 2.622 | 1.311 | 0.656 | 0.390 | 0.328 |

At equal pitch the stopped ideal pipe uses half the open length. Test a chord with full, restricted and zero input. Record the pressure decay separately from the room reverb. With the reservoir empty and inlet shut, no new note can speak.

## Music made by the landscape

**First trial.** Place two identical Aeolian harps at an exposed window and under shelter. Consume the same authoritative gust and local exposure as vegetation. Resolve across-string velocity in the instrument frame. Compare the existing [Artisan AT07 harp](https://github.com/Kgray44/The-Unwritten-Lands/blob/591759e40d9a7cbe69cdf75ee701fd1ec89929d6/Source/UnwrittenLands/Artisan/Inheritance.h) before adding code. Its Fundamental, AdvanceHarp and eight partial envelopes already distinguish string tuning from wind excitation. Adapt the accepted version, respect its step range and input bounds and never count squared envelope as joules. Rotate the frame, enter calm, let residual sound decay and resume after streaming without a phantom gust.

- Wind chimes use suspended lengths, material, clapper travel, collision, exposure and damping. Give players a tie-back or stow interaction. Mountain window harps, wind flutes and driven percussion respond to actual fields.
- Rain chains, water bells, musical fountains and water-driven percussion use drop or flow events with bounded aggregation. A dry ornamental fountain remains quiet. Resonant bridges and musical stepping stones respond to real contacts, including two players crossing together.
- Translate measured pressure trend into pitch, wind into rhythmic density and rainfall into soft strikes. Show the mapping and sensor quality. Missing data is distinguishable from calm. Offer a silent visual alternative. Keep weather inference in Weatherglass, sensor conditioning in Instrumentation and Control and sound generation here.
- Signals include ship bells, departure horns, railway whistles, coded pulses, alarms, doorbells and a three-note sawmill-full cue. Trigger once on the actual state transition, debounce, reset when cleared and rate-limit. Never substitute decorative music for the only warning or bypass mute preferences.
