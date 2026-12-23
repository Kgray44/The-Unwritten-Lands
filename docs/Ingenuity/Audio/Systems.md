# Audio Engineering · Inside the signal path

[Subproject](README.md) · [Bench calculations](Bench.md) · [Studio](../../Cadence/Studio.md) · [Shared contracts](../../43-EXPANSION-INTEGRATION.md)

## Trace a sound

A pickup excites an instrument input. The preamp raises level. Effects change the signal. A fader sends it to a power stage. A passive crossover divides the driven output across woofer and tweeter. The cabinet radiates into a room. In a second design an active crossover sits before separate amplifiers. Show both on the bench and explain why their connections differ.

| Connection | Required description | Diagnostic |
| --- | --- | --- |
| Mechanical input | Strike, string, key, support, travel, force model, event time | Stuck key, lost contact or insufficient stroke |
| Acoustic input | Simulated sound at a point, orientation, pickup pattern and eligible buses | Source out of range, obstructed or excluded by consent |
| Microphone, pickup, instrument or line | Direction, channel layout, nominal reference, source and input impedance where modeled, headroom, balance and coupling | Weak level, input overload, loading or wrong jack |
| Digital audio | Sample rate, channel order, format, clock, buffering and consent labels | Mismatch requires an explicit converter, resampler or compatible adapter |
| Control and music | Protocol, range, units, note or gate identity, sample period, validity and timestamp | Stale sensor, trigger without return, unsupported channel |
| Power and speaker drive | Supply, return, rated range, permissible load, actual model, current and thermal limits | Open, overload, incompatible drive or unavailable supply |
| Radiation | Spatial origin, orientation, frequency-dependent response, source level convention and directivity | Reversed polarity, blocked grille or missing driver |

Every connection carries stable kind, ID, revision, authority and permitted direction. Do not join active outputs with a passive Y cable. Provide deliberate mixing, summing, splitting, isolation, channel mapping and polarity inversion. Fan-out changes actual load where modeled. Describe unsupported effects, including cable behavior beyond the current approximation. A note command cannot power a solenoid. A signal cable cannot supply amplifier output power just because samples are present.

## Playable components

**Sources.** Offer single and paired pickups, simulated dynamic and condenser microphones, contact transducers, test oscillator, noise, impulse, sweep, keyboard, player piano, sequencer, phonograph and permitted recorded material. A virtual microphone samples eligible in-world sound. Access to the computer microphone is a separate, explicit Studio permission. A microphone stand needs attachment and angle. Compare on-axis and off-axis pickup and handling noise.

**Front end.** Set preamplifier trim, input selection, pad, tone, phase or polarity where supported, high-pass filter, level meter and bypass. Maintain a clean reference path. Give an optional transistor, valve or modeled ideal stage a named transfer curve, headroom, noise floor and limitations. Simple controls adjust meaningful parameters. Never label a shaped waveform as a solved transistor circuit.

**Mix desk.** Route inputs to strips with pre/post-fader sends, pan, channel EQ, mute, solo, inserts, subgroup, return, aux monitor and output matrix. Show signal before and after each stage, peak hold, clipping, headroom and bus destination. Private audition, record, room and public program remain distinct. Solo on headphones must not mute a public hall. Mute automation ramps to avoid clicks.

**Effects rack.** Provide gain, high-pass, low-pass, shelving and parametric EQ, compression, limiting, overdrive, distortion, delay, reverb, chorus, flanger, phaser, tremolo and vibrato. Expose meaningful units and bounded ranges for cutoff, Q, threshold, ratio, attack, release, delay, modulation depth/rate, feedback and wet/dry mix. Match levels for bypass comparisons. Keep a creative hall effect separate from the actual room. Smooth parameters, control aliasing for strong nonlinearities and cap tail work.

**Synthesis.** Build analog-style and modular patches from oscillator, noise, mixer, voltage-controlled filter and amplifier models, envelope, low-frequency oscillator, trigger, gate, sequencer, clock divider, sample-and-hold and modulation routing. Specify whether a connection is a modeled voltage or normalized control and define pitch scaling. Save parameter units. A theremin maps distance to pitch and amplitude with calibration, handedness and an accessible two-axis alternative. Verify an unpatched output stays quiet.

**Reproduction.** Assemble a headphone monitor, bookshelf pair, floor-standing speaker, subwoofer, workshop intercom, battery radio, home cinema or listening room, portable PA, outdoor system and concert array. Choose passive or active topology. Mark latency and alignment per path. A stereo pair has two world positions and one program time. A portable receiver loses signal or power under declared world conditions. No device implies internet streaming.

## Recorders and communications

- Offer acoustic horn and groove mechanisms, phonographs and gramophones, magnetic and tape recorders and digital machines. Model transport speed, start/stop, duration, wear if enabled and supported bandwidth. A mechanical disc played at half speed takes twice as long and drops an octave in the ideal fixture. A time-preserving digital stretch requires a separate processor.
- A recording medium stores a reference to an authorized take or cleared, bounded render plus format, channel count, length and provenance. Keep the authoritative media file separate from replicated machine state. A shared roll of note commands can be rearranged. A rendered room take plays back its recorded perspective. Avoid recapturing its own output unless deliberately routed.
- Route doorbells, clock cues, ship signals, machine completion, weather alarms, a talkback station and a stage monitor through distinct zones. Give the workshop intercom a visible talk control and a destination indicator. Grant by source, listener, room and time. No ambient eavesdropping through walls, unannounced recording or relaying a muted player through another bus.
- Every derived send inherits its source restrictions. Exclude disallowed contributions before nonlinear processing or mixing. Where an isolated mix cannot be guaranteed, refuse the send or capture and explain which input to remove. On revocation invalidate queued material, clear delay and reverb state containing it and close unauthorized routes. Respect [Studio consent](../../Cadence/Studio.md#recording-privacy-and-sharing).

## Runtime and stability

Validate topology, ownership, feedback paths and load limits on the authority side. Compile immutable bounded processing plans away from the audio callback. Apply ordered parameter ramps and changed plans at a block boundary with a short crossfade. Tag input and output by graph revision so stale edits cannot re-energize removed parts. Retire old state off the render thread. Keep asset loading, network waits, world traversal, file operations and unbounded allocation out of that thread.

Reject algebraic signal loops. Support deliberate feedback only through explicit delay and a bounded stable model. Limit loop gain, accumulated energy, latency, channels and voices. A simulated feedback experiment gets a constrained preview, watchdog, immediate silence and visible explanation. Reject non-finite coefficients, invalid rates, runaway values and unsupported patches before activation. Preserve the last good plan unless the fault requires disconnection. A player’s final output ceiling, quiet mode and mute always apply, even when experimenting with game physics.

The server validates controls, energy, device state and transport, never a client’s speaker volume. Replicate compact state and program changes. A listener can render a cheaper source without changing upstream work. On unload settle physical drives and media position analytically where supported. On return fade in at the live phase. Persist routing, components, policy and positions. Discard temporary DSP buffers and live microphone grants. Record latency, graph rebuild times, peak voices, underruns and memory per device class.
