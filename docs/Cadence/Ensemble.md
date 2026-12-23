# Ensemble · How a stranger joins in tune

[Cadence](README.md) · [Studio](Studio.md) · [Runtime](Integration.md) · [Listening trials](Field-Tests.md)

## One score, many arrangements

Author a playable solo reduction, a lead, a reply, inner harmony, low line, pulse, fills, drone or color and deliberate rests. Mark the essential voices **by section**, each part’s sounding range, physical technique, allowable transposition, entry and exit markers, velocity layers, held-note rules, fallback and compatible substitutions. A role is a job, independent of the instrument. A hand drum solo can express the tune’s distinctive rhythm without pretending it has violin pitches.

| Players | Example arrangement of When the Tide Calls |
| --- | --- |
| One | Guitar carries the hook, walking bass and light pulse, leaving breathing room. |
| Two | Violin takes the next marked pickup. Guitar drops the high doubling and keeps the pulse. |
| Three | Concertina answers the violin and fills long rests with inner harmony. |
| Four | Cello takes the bass. Guitar simplifies its low strings. |
| Five | Drum defines the beat. Guitar switches to offbeat strokes, leaving the downbeat clear. |
| Six to eight | Add a whistle turn, second string reply and harp texture only where written. Allow rests and rotations. |

1. Collect eligible players and their chosen instruments, requested parts, current notes, consent, playable ranges and automatic or free status. Reserve manual parts and announced solos. Never rewrite a live player’s notes to satisfy the arranger.
2. At the next marked boundary keep working assignments where possible. Fill an essential missing melody first if playable, then the distinguishing rhythm, bass or harmonic support for this section. Prefer a requested role, a natural range and minimal movement. Break ties by stable session order, with optional rotation across repeats. Emit the same assignment revision to all participants.
3. Remove duplicate coverage as new parts enter. Tie or release outgoing notes and ramp gains. For abrupt loss, use the next safe beat for a short fallback, then the phrase for full redistribution. Never restart the piece on a roster change.
4. Four violins get distinct lead, lower harmony, answering phrase and short rhythmic bowing. For eight drums, stagger downbeats, offbeats, fills and rests. Where no authored line fits, offer a supported pulse, another instrument or listening. Do not render eight phase-identical copies. Keep total loudness bounded and the quietest intentional part audible.
5. A player who presses Stop gets immediate release. A planned exit may ring out naturally. Stop an empty group after release tails unless a real machine remains the performer. Losing the founder transfers moderation under the world’s rules. Transfer of a session never grants instrument ownership.

## Timing contract

Store score-relative integer ticks and an explicit pulses-per-quarter value. Start fixtures at 960 PPQ. Represent pickup length, bar numbering, metre, tempo map, groove, repeats and section jumps separately. BPM in these examples counts quarters. A constant-tempo segment lasts **60 × ticks / (PPQ × BPM)** seconds. Accumulate from segment anchors in high precision, then map absolute event times to device frames. Avoid rounding every delta.

**Worked entry.** At 96 BPM in 4/4 one beat lasts 625 ms, a bar lasts 2.5 s and an eight-bar phrase spans 20 s. With a downbeat at session second 0, a join at 8.10 s can take a marked pickup at 9.375 s into the fifth bar at 10 s. If that pickup misses the scheduling deadline, choose a later legal entry. Do not play missed notes in a burst. At 48 kHz the pickup is frame 450,000. Test that exact beat using an impulse fixture before judging slower bowed attacks.

**Guard the clock.** A performance has a session ID, authority epoch, score and arrangement versions, transport generation, world instance, monotonic reference time, tick anchor, tempo and metre segments, key and tuning reference, section, pass, next transition, role revision and performer list. A change includes an effective tick. Key, intensity, ending, repeat and song changes go through the same queue. A tempo change preserves the tick at the boundary and recomputes future times. Use an authored bridge or end cleanly if two songs cannot segue.

Keep this clock independent of rendering, calendar acceleration and changing view distance. In true solo pause, freeze transport and resume from a fresh audio anchor. A network menu leaves the shared time running. A time skip advances modeled machines through their own approved intervals and resynchronizes the current pattern position without replaying hours of audio. Do not stretch the music when the player sleeps.

## Multiplayer and failure

- The host validates range, invitation, seat, instrument possession, version, rate, note count, key range and permissions. Send a versioned score or authorized compact event data plus scheduled controls. Keep device names and private library paths local. Unknown content gets a compatible declared fallback or a silent listener with a reason.
- Estimate host offset with repeated timestamp exchanges and uncertainty. Schedule ahead for the measured jitter and render buffer. Convert to a local sample clock and slew small error gradually. On a large discontinuity release stale notes, request a fresh snapshot and re-enter on a marker. Log corrections. Never drive onset from a replicated animation frame.
- Give each note a performer, channel, generation and unique instance. Order changes per source. Reject duplicates, stale generations and invalid times. Reliable stop, periodic held-note snapshots, bounded timeouts and disconnect cleanup recover lost releases. Rejoin from the current pass, pedal and active-note state without replaying attacks. Cold world loads begin human sessions stopped.
- Monitor live notes locally with minimal latency. Carry timestamped attacks and releases with a playout buffer for remote listeners. Offer synchronized monitoring with declared added delay and optional assisted entry. Suppress the returning local copy. Never promise latency-free remote improvisation. A private monitor never leaks into a shared recorder.
- A machine that slows follows its solved shaft. Conform a capable controlled drive to the group within its limits or announce drift and let the machine play freely. Do not quantize a failing motor into apparent health.

## Musical time and distance

Use listener-specific propagation **once** through Resonance. Musical synchronization prioritizes coherent nearby parts. **Hybrid**, the default, retains room reflections, direction, occlusion and level while compensating close ensemble direct-path delays. Fade toward physical travel time for distant observers with smooth retiming and hysteresis. Physical mode applies supported path delay to each world source. Keep timing assistance separate from acoustics. Use a dry self-monitor only on request.

At the illustrative 343 m/s, direct travel is 2.9, 29.2, 72.9, 145.8 and 291.5 ms at 1, 10, 25, 50 and 100 m, then 1.46 and 2.92 s at 500 m and 1 km. Reference the active atmospheric model when available. Across a valley, an ungrouped horn and its response retain the journey. Compare listeners on deck, on shore and moving away. Keep a muted or distant listener out of the authoritative timing loop.
