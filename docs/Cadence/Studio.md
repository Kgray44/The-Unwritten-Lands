# Studio · From a hummed idea to a shared performance

[Cadence](README.md) · [Ensemble timing](Ensemble.md) · [Songbook](Songbook.md) · [Recording equipment](../Ingenuity/Audio/Systems.md)

## One manuscript

The pocket songbook opens to the current piece. A leather cover bears the maker’s emblem. Page turns reveal a title, writer, key, tempo, metre, inked parts and marginal sketches. A quill traces the chosen notes while they sound. At the bench, unfold a wider arrangement. Keep fingers and keys in view during performance. Use original parchment, quick transitions, readable plain type, immediate cancel, reduced motion and a compact controller-friendly view. No handwriting requirement.

All editors project the **same revision**. Switching views never flattens expressive data. Mark unsupported details and preserve them unchanged. Work on a local draft, audition privately, undo and redo grouped changes, autosave recovery copies, fork a new arrangement or publish a named revision to the selected audience. A rehearsal continues on its pinned version until a safe agreed transition.

| Editor | Primary gesture | Detail available |
| --- | --- | --- |
| Melody builder | Tap rising or falling steps, rests and durations, then listen | Scale hints, repeat, phrase length and a singable range |
| Chord builder | Place a chord under the tune | Key, voicing, inversion, rhythm, harmony warnings and bass movement |
| Piano roll | Draw, move and resize events | Pitch, velocity, aftertouch where supported, automation and a visible original take |
| Staff | Write standard notation | Clef, spelling, accidentals, ties, slurs, tuplets, articulations, rests and transposing instruments |
| Live recorder | Count in, play, overdub or punch in | Metronome, input offset, raw timing, optional quantization strength and take selection |
| Mechanical editor | Wrap the phrase around a cylinder or cut a roll | Lane limits, travel, reset time, collision warnings and unplayable notes |
| Multitrack | Arrange sections, tracks and returns | Intro, verse, chorus, bridge, repeat, coda, loop points, pan, gain, mute, solo and export |

A suggested accompaniment uses authored patterns aligned to chords, phrase markers and playable ranges. Audition gentle guitar, string quartet or maritime folk versions of the same eight bars. Show unresolved harmony and range problems. Let the writer edit, reject or keep the generated tracks. Never overwrite the original line. Preserve an unquantized take alongside any edited part.

## Hands on the keys

Keyboard rows provide white and black note layouts, movable root, octave shift, chord bank and sustain latch. On controller use a radial scale with octave and chord modifiers, stick bend, trigger dynamics and sticky alternatives. Display concert and written pitch where they differ. Free mode plays out-of-key notes. Highlight, snap and beat correction are three independent choices.

**Studio first visit.** Sit at a piano, choose a local device and input channels, play a private test, verify range, calibrate timing, set a velocity curve and pedal polarity, then arm the desired track. Show where the next note goes. Playback and editing remain usable without hardware. A missing device restores the ordinary input layout and leaves the last mapping available for reconnection.

| Input | Interpretation and cleanup |
| --- | --- |
| Note On, Note Off | Treat zero-velocity Note On as release. Match repeated same-pitch attacks by documented per-channel ordering and assign separate internal IDs. Preserve attack and release velocity where present. |
| CC64 | Default damper threshold 64. Released keys lift visually while their strings ring until pedal up. Store pedal transitions separately from note length. Support continuous response only on compatible profiles. |
| Bend, modulation, expression, pressure | Store timestamped curves with explicit bend range and routing. Distinguish channel and polyphonic pressure. Name unsupported controls and retain recoverable data. |
| Program or controller mapping | Bind to known local controls with conflict preview. Ignore untrusted device-specific commands. Do not change shared instruments from incoming program messages without consent. |
| Disconnect, panic, lost focus or seat | Finalize a recoverable partial take, release held and sustained notes, cancel automation, clear button latches and silence sends. Ignore late releases from the old device generation. Reconnect disarmed. |

Use the [MIDI Association message summary](https://midi.org/summary-of-midi-1-0-messages) for protocol semantics. Prove timestamps, controller coverage, device discovery, hot-plug and scheduling on the target build before advertising support. Convert device time to the performance clock once. Measure input to acoustic output separately from estimated software latency. Store compensation as reversible metadata. Do not send raw device traffic to peers.

## Recording, privacy and sharing

Distinguish a **score** (what can be played), a **take** (what someone actually played) and an optional **audio recording** (the rendered sound at a named listening point). An authored piece can have many arrangements. A score cannot reconstruct exact room audio or a person’s voice. Each take records the score revision, transport changes, input expression, effective assistance, instrument fingerprints, performer grants and permitted edits. A room render also records listener position, authorized stems, duration, encoding and asset rights.

1. Default to a private, local take of the player’s own musical events. Show armed tracks, count-in, remaining space, monitoring path and a persistent recording indicator. A normal Play action never opens the microphone.
2. Require explicit consent for each included participant, live voice, recording and subsequent sharing. Separate permission to listen, perform, edit, duplicate and redistribute. If a source declines, exclude its dry and effected paths. If a mixed return cannot be separated, disallow that capture. Record only authorized stems. Revocation stops future capture and closes affected sends, including loops and delayed buffers. Describe what has already been shared.
3. Save incomplete work recoverably on interruption, quota or storage failure. Cap durations, track counts, event rates, nesting, local space and import size. Validate finite values, identifiers, bounds, tempo, overlap and expansion before allocation. Unsupported content opens read-only with a reason. Reject executable payloads and remote references.
4. Preview the exact outgoing package. Default to sharing a playable score with attribution and cleared dependencies. Exclude voice, raw takes, private notes, precise locations, device metadata and photographs unless independently selected and authorized. A physical gift conveys that permitted copy only. Handle edit collisions by preserving both revisions. Support mute, block, unshare and local deletion. Do not imply revocation can recall copies already exported.

Optional vocals include authored singing, humming, harmonized parts, original lyrics, instrumental karaoke and consented live microphone performances. Provide independent monitor, input test, push-to-talk, mute and captions. A player can join instrumentally with microphone permission denied. Voice, party chat and in-world sound are separate routes.

## The pedal test

Play C4 softly, depress the pedal, release C4, strike C4 hard, add E4 and G4, release all keys, then lift the pedal. Repeat with unplug instead of pedal-up and with a second performer using Play Together. Compare note IDs, key motion, audible attacks, damping, local latency and remote playback. Reopen the raw take, create a quantized copy and undo the edit. Neither the expressive input nor the other player’s part should change.
