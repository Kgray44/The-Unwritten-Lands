# Audio Engineering · The listening bench

[Subproject](README.md) · [Signal path](Systems.md) · [Cadence trials](../../Cadence/Field-Tests.md)

These are reproducible in-game fixtures, with proposed tolerances for the named ideal models. They do not rate real equipment. Use one reference clip, calibrated synthetic inputs and a matched listening level. Keep player volume comfortable and independent of simulated power. Run extreme tests on silent captures.

## Follow one chord

Place a pickup, preamp, volume control, powered mono amplifier, cabinet and supply in an ordinary workshop. Show a parchment schematic aligned to the real components. Select a connection to see the signal here, available headroom, what loads it, its units, which model was used and the next useful adjustment. Flip between routing, time trace, spectrum, response and power. Keep engineering overlays out of photographs and ordinary play.

1. Compare direct guitar, monitored signal and cabinet at the same musical tick. Solo one point privately. Unplug a lead and find the last meter with signal.
2. Turn up the preamp until its output clips. Reduce the master. The result gets quieter while upstream clipping remains visible and audible. Lower trim, restore the level and confirm recovery.
3. Pull the supply, reconnect it, remove the cabinet, then delete a busy node. Watch stored energy, current, disconnected leads and the underlying acoustic source. Undo only if the physical transaction remains valid. Reload with one authoritative copy of each part.
4. Place a second cabinet in another room, then a concert array outdoors. Walk away as another player edits a channel. Compare what a performer, a nearby listener and a remote listener hear. Ensure the same machine does the same work if all three mute playback.

## Reference calculations

| Fixture | Calculation | Expected result |
| --- | --- | --- |
| Digital gain | Amplitude ratio = 10^(dB/20). A sine with peak 0.25 full scale gains 12.0412 dB. | Peak reaches approximately 1.0. A further increase flags overload before the protected output. Distinguish peak dBFS, RMS voltage, acoustic level and watts. |
| Loading | Ideal 1 V RMS source through 1 kΩ into 9 kΩ. Add a second 9 kΩ input in parallel. | First 0.900 V RMS, then 4.5/5.5 ≈ 0.818 V RMS. Never clone the open-circuit reading at both loads. |
| Ideal power stage | 8 V RMS sine into a resistive 8 Ω fixture. Use I = V/R and P = V²/R. | 1 A RMS, 8 W out. At 80% efficiency and zero idle draw require 10 W in, 2 W losses. Over 30 s account for 300 J in, 240 J load and 60 J losses. |
| Supply limit | Restrict that fixture to 5 W in, with no stored energy. | At most 4 W delivered, equivalent to 5.657 V RMS for an ideal clean sine. Show limiting or an explicit trip. |
| Filter | One-pole low-pass or high-pass at its specified corner | Magnitude 1/√2 or about −3.01 dB. Compare octave points and phase. State discretization and sample rate. |
| Alignment | 48 kHz fixture, intentional 10 ms delay | An impulse arrives 480 frames later before acoustic propagation. Measure processing latency separately. |

Use ±0.1 dB for steady linear gain, ±1% for bounded resistive energy and ±1 sample for an offline known delay after compensating declared block latency. Report actual residuals and model revisions. Silence has no finite log amplitude. Use a floor indicator. For reactive loads derive real power from mean instantaneous voltage times current over a stated window. Nominal loudspeaker impedance cannot establish real broadband watts or acoustic SPL. Label estimates where calibration is absent.

## Build two cabinets

Choose a driver with measured or authored impedance and sensitivity reference, frequency range, excursion and thermal limits, mounting geometry and directivity. Where available expose resonance Fs, Qts and Vas with source and uncertainty. If essential data is unavailable choose a compatible preset or show which prediction is unavailable. Do not invent physical measurements.

- **Sealed.** Compare the same woofer in two net air volumes after allowing for driver, brace and port displacement. In an ideal lumped sealed approximation the resonance ratio is √(1 + Vas/Vb). At Fs = 40 Hz, Vas = 30 L and Vb = 15 L predict roughly 69.28 Hz. Doubling Vb to 30 L gives 56.57 Hz. State assumptions, losses and the region where the model is reliable.
- **Ported.** Choose net volume V, port area A and effective length L including declared end correction. Estimate Helmholtz tuning as c/(2π) × √(A/(V L)) using SI. For 343 m/s, 0.030 m³, 0.003 m² and 0.20 m effective length, expect about 38.6 Hz. Doubling length lowers tuning by √2. Check fit, excursion and flow limits. A tuning estimate alone cannot predict full output.
- **Crossover.** Select driver pair, crossover type, corner, slopes, gain, delay and polarity. Plot electrical transfer and predicted acoustic sum separately. Sum coherent complex pressures at a defined listening point. Show a polarity reversal and a displaced tweeter. Never sum dB values directly. Flag out-of-band drive or insufficient model data.
- **Room.** Save a listening position. Rotate and move the cabinet, then move the listener and open a door. Compare the anechoic estimate, the supported room model and the actual in-game capture. Show response, decay, dispersion and reflections only to available precision. Use level-matched blind switches and preserve the player’s original settings.

## Acceptance across the nine phases

| Trial | Evidence required |
| --- | --- |
| AE01–03 · One audible cabinet | Before/after patches, invalid link reason, same chord, traces, energy residual and repair by a second player. |
| AE04 · Live repatch | Change filter and delay during a held note. Reject an instantaneous feedback loop, corrupt control and stale revision. Confirm clean mute, safe fallback and no stuck return. |
| AE05 · Two boxes | Net geometry, driver profile, predicted and actual response, impedance assumptions, polarity reversal and a level-matched listening comparison. |
| AE06 · Private take | Mix an allowed source and a declined voice through a shared effect. Verify isolation or capture refusal. Revoke access mid-delay, move the medium and reconnect. |
| AE07 · A powered key | Compare commanded and achieved attacks against rated load, low supply, stall and heat model. Silence after a failed strike is correct. |
| AE08 · Harbor concert | Multiple listeners and zones, a moving boat, a late join and a connection loss. Confirm synchronization, bounded tails, priority of warnings and independent mute. |
| AE09 · Endurance | Fixed 30-minute reference session plus longer soak. Log callback percentiles, worst block, underruns, memory high-water, graph edit time, dropped voices, changes in clock error, restart and safe shutdown. |

Before a performance run record hardware, audio device, rate, block size, world, build, settings, graph size and selected workload. A 256-frame block at 48 kHz spans 5.33 ms. Measure the entire callback against its deadline. Escalate from one source to a full ensemble, many distant bells and repeated graph edits. Target zero underruns in the declared supported case. Record the first overload. Reduce distant partials and optional reflections before losing musical attacks, controls or warnings. Report only tested capacity.
