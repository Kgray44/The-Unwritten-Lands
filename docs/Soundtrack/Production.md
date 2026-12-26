# Project Symphony · From first sketch to playable editions

[Soundtrack](README.md) · [Catalogue](Catalogue.md) · [Copy the cue sheet](Cue-Sheet.md) · [Track 01 tools and workflow](../../Soundtrack/Blueprint.md) · [Listening tests](Listening-Tests.md)

The working unit is one composition, an approved recording revision and a set of named arrangements. Keep the album sequence separate from the stable ID. Preserve enough information for another musician to change a single entry, hear it in context and regenerate the score.

## What Track 01 taught us

The approved 48 kHz, 24-bit stereo WAV of Where the Ink Begins V.3 stays in the production archive. [PR #155](https://github.com/Kgray44/The-Unwritten-Lands/pull/155) supplies a listening copy and a reconstruction. The [comparison report](../../Soundtrack/Review.md) is the authority for subsequent changes. These are the original comparisons at [revision ad530c2](https://github.com/Kgray44/The-Unwritten-Lands/commit/ad530c293b20ad3b09caeb2de53a22d040adfd93).

| Full performance | Spectrum cosine | Chroma cosine | Envelope correlation |
| --- | ---: | ---: | ---: |
| Initial | 0.7661 | 0.9169 | 0.6727 |
| Pass 5 | 0.8105 | 0.9297 | 0.8718 |
| Pass 13 | 0.8666 | 0.9510 | 0.9612 |

The figures compare rendered sound. Chroma can hide octave errors. A close amplitude envelope can coexist with a wrong inner line. The revised 2,189 attacks include 477 readings from three stereo scenes. Preserve the distinction between source notes, edits, prominent heard lines and inferred support. The notation MIDI and tied MusicXML agreed on the tested events. The performance MIDI deliberately keeps expressive timing. Sheet agreement alone cannot establish the hidden orchestration of a stereo source.

**Production decision for 02–47** · Capture the playable arrangement and performance before committing to the stereo mix. Retain separate takes and exportable layers for generated material where available. For stereo-only contributions, identify the source region, exact edits, permitted use, limitations and confidence. Keep alternate readings separate from recovered source notes.

## Session sequence

1. **Brief.** Copy the [cue sheet](Cue-Sheet.md). Select a catalogue ID, intended player moment and something the player must still hear. Establish the lead identity, any borrowed theme from this collection, a contrasting colour and a reason to stop.
2. **Write.** Audition the original melody and harmony on a bare instrument. Check the bass, rests, key, meter, pickup and phrasing. Try a reduction before expanding the orchestra. Save the sketch and decisions.
3. **Orchestrate.** Assign parts, transpositions, ranges, divisi, breathing, bowing and percussion roles. Mark sections and handoffs. Keep sample patches, tunings, articulations, keyswitches, pedal and expression lanes editable.
4. **Perform and print.** Preserve the DAW project, source takes, conductor and continuous tempo map. Export from a common sample zero, with pre-roll, pickup, silence and full release documented. Prefer the 48 kHz, 24-bit stereo reference convention for delivery. Record any different native or delivery formats and conversions. Print dry tracks, family stems and effects separately.
5. **Edit and review.** Log source and destination times, muted material, gain changes and fades. After a cut, check the pulse on both sides and recalculate downstream markers. Audition transitions in context with and without a click. Revisit the arrangement or performance if a mix fix obscures a line.
6. **Approve.** Supply a level-matched listening copy and revision notes. Record KG's decision against the exact master, date and checksum. An unreviewed change gets a new revision. Never silently replace an approved file.
7. **Prepare editions.** Derive score, parts, performance files, game variants and Cadence reductions from the same identified arrangement. Changes to a source event require rechecking affected exports. Verify instrument roles and rights independently for each use.
8. **Release and test.** Reopen the archive, audition the arrangement, inspect the score and validate the approved delivery set. Then check the imported assets on the actual [game routes](Listening-Tests.md). Record separately what passed offline and what was heard in play.

## Delivery checklist per composition

| Deliverable | What to preserve | How to check |
| --- | --- | --- |
| Listening masters | Lossless WAV, high-quality MP3, credits, revision and sign-off | Verify lossless checksum and duration. Allow for compressed playback delay. Listen to beginnings and tails. |
| Source session | Reopenable DAW project, dry individual recordings, takes, edits, routing, automation, plug-in versions and rendered substitutes | Reopen a copy and change one attack without replacing the full mix. |
| Performance | Full Type 1 MIDI plus individual MIDI from common zero, conductor, tempo, meter, pickup, markers, velocities, pedals, expression and articulations | Import into the intended DAW. Check at least an early and late marker, rubato and instrument separation. |
| Printed music | Conductor PDF and MusicXML, individual PDFs and editable parts, notation MIDI, instrument map, transpositions and percussion legend | Compare tied sounding events, rests, measures and part files. Have musicians check reach, breath, turns and practical tempo. |
| Mix components | Aligned dry tracks, orchestral family stems, separate returns, reference mix and gain map | Recombine at documented levels. Explain differences due to nonlinear bus processing. Check mono, stereo and missing-layer cases. |
| Arrangement map | Bar and sample positions, section names, entries, exits, transitions, loop bounds, tails, allowed layer combinations and intensity variants | Audition every allowed seam, including the shortest legal exit, at the imported sample rate. |
| Provenance | Instrument and library manifest, versions, performers, source or generation records, permissions, credits, territories or usage limits and substitutions | Confirm album, game, downloadable parts, stems and player uses separately. Flag unclear rights before distribution. |
| Evidence | Revision log, checksums, verification report, listening observations, tradeoffs, unresolved readings and next action | Identify the exact files tested and reproduce the review from a clean copy. |

Keep licensed sample libraries, private project files and original archive media in approved storage. Commit only distributable materials, relative references and reproducible instructions. Link the rights-cleared release package from its cue sheet. No personal filesystem paths, credentials or private recordings in the public tree.

## One piece, several uses

For **09 Lantern Hollow**, audition these ten possibilities. Produce the arrangements that answer a real listening need. Four per piece would yield 188 arrangements across the catalogue. That is an illustration of reuse, with no per-track quota.

| Edition | How to make it | What earns it a place |
| --- | --- | --- |
| Concert | Uninterrupted full arc and authored ending | Album listening works without the scene. |
| Exploration | Select compatible moving layers and several exits | A long walk can change direction naturally. |
| Sparse | Remove pulse and surplus inner motion | Footsteps, birds and streams remain legible. |
| Discovery | A short lift with a clear cadence | A clearing feels briefly distinct. |
| Night | Revoice lower and leave longer gaps | Darkness has a character beyond a volume change. |
| Rain | Change texture where the rain occupies the mix | The player can still locate weather and shelter. |
| Solo piano | Rewrite voicing, register and pedal | A single player can carry it. |
| Campfire | Divide the line among a small acoustic group | It leaves room for voices and a natural ending. |
| Cadence | Supply playable roles, joins, count cues and fallback lines | Each available player has something meaningful to perform. |
| Extended | Develop the material with longer breaths and returns | Long-form listening rewards attention without a mechanical repeat. |

Share synchronized stems for compatible variants. Record a separate take when phrasing, harmony, tempo or ensemble changes. Never count a preset that mutes one stem as a newly written piece.

## Verification discipline

- Compare the whole performance and written playback separately against the correct master. Use a common clock and inspect sections, transitions, stereo space and tails. A better aggregate can conceal a worse release. Keep prior evidence and explain the tradeoff.
- For every new ensemble, confirm the [tool assumptions](../../Soundtrack/Blueprint.md) before reuse. Track 01's spelling, 6/8 and 3/8 grouping, single rhythmic voice per staff, transpositions and percussion map are specific to its edition. Extend the exporter and tests for other keys, metres, tuplets or polyphony.
- Check score exports independently of playback. Retain both expressive performance offsets and readable notation. Verify the source and edition mapping where they differ. A nonblank PDF can still have a bad page turn.
- Log remaining issues and owner listening decisions. Do not set a universal similarity threshold for original arrangements. A deliberate piano reduction will differ from its orchestra.
