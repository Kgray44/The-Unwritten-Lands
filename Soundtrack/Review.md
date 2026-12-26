# Track 01 · How close is the reconstruction?

**Revision 2 · Pass 13** improves all three comparisons in every rehearsal section A through P relative to pass 5. The approved master, comparison algorithm, window times and reference mask are unchanged. Improvements reflect the combined effect of transcription, MIDI dynamics and sample playback changes. General MIDI players will sound different.

**The strongest evidence is the saved score.** Of 2,189 attacks, 1,711 retain the pitch of a pre-edit Concert V note. One shaker attack comes from the edit record. The other 477 are readings of generated stereo material, including 188 prominent pitches and 289 inferred supporting events. The underlying instrument identities, articulations and doublings in the three stereo scenes cannot be recovered with certainty. A whistle represented by a flute sample, for example, will have different attacks and breath noise.

## What survived the edits

The [pre-edit MIDI](01-Ink/Source/Pre-edit-V.mid) contains 1,799 attacks across 19 parts. The [cut list](01-Ink/cuts.csv) records 20 muted introduction notes, 53 heavily gated guitar notes, two descending flute notes and 13 piano overlay notes. The gates were audio fades. Treat the binary retain/remove choice near their edges as an interpretation. The reconstruction preserves the other plucked layers, extends the final high flute note, lengthens the ensemble hold, softens the shaker and carries one extra hit into the release.

The updated [scene readings](01-Ink/Source/Scene-edits.csv) take precedence over the earlier traces. The [recovery script](tools/recover.py) documents the timing offsets and handwritten scene traces. The timeline uses the earlier tempo track plus the edited transitions. Original source times in cuts.csv and trace times inside the 92-second generated take differ from the final wall clock in events.csv. An attack in the latter is in seconds from the start of V.3. The source column distinguishes score, edit, heard and inferred. All velocities are playback decisions.

## Full-length playback tests

The reference was the approved 48 kHz, stereo, 24-bit PCM master with 10,884,298 frames. Its SHA-256 is `6cccde69dd3461563ce3c4147699faecd7aaa5e9705a95bf648125f5b1ee0a2d`. The PR carries the existing MP3 listening copy. The lossless master stays in the production archive.

Each pass decoded the saved MIDI, sounded the notes with multisamples and rendered stereo PCM at 32 kHz. The player uses track ID, pitch, velocity, duration, tempo, MIDI expression where present, the supplied patch table and separate room responses. No master audio, rendered stems or generated scene clips enter the player. The comparison and later gain fitting use the master separately. MP3 encoding happens after the PCM render. The final performance MIDI is 226.756219 seconds, about 0.01 ms longer than the master. Matching total length alone says nothing about internal alignment.

| Run | Spectrum | Chroma | Envelope r | Change under test |
|---|---:|---:|---:|---|
| [0](01-Ink/QA/Pass-0.csv) | .7661 | .9169 | .6727 | Initial score plus scene traces |
| [1](01-Ink/QA/Pass-1.csv) | .8035 | .9305 | .6827 | Pickup and duet corrections, cello sample, supporting voices and track balance |
| [2](01-Ink/QA/Pass-2.csv) | .8080 | .9273 | .7999 | Scene dynamics, tuned drum playback and reinforcement under the bowed bass |
| [3](01-Ink/QA/Pass-3.csv) | .8104 | .9295 | .8062 | Release bass earlier, bring out the whistle return and leave more piano decay |
| [4](01-Ink/QA/Pass-4.csv) | .8105 | .9297 | .8714 | Smooth, bounded note-velocity correction against run 3 |
| [5 · previous](01-Ink/QA/Pass-5.csv) | .8105 | .9297 | .8718 | Refine the fade at 3:10.6–3:15.4 |
| [6](01-Ink/QA/Pass-6.csv) | .8228 | .9366 | .8170 | Re-read scene bass, adjust attacks and drum resonance |
| [7](01-Ink/QA/Pass-7.csv) | .8321 | .9378 | .8504 | Revoice upper strings, change the exposed flute sample and shorten bass decay |
| [8](01-Ink/QA/Pass-8.csv) | .8554 | .9479 | .8368 | Fit part balances and revise individual attack velocities |
| [9](01-Ink/QA/Pass-9.csv) | .8550 | .9473 | .8521 | Refine the return, bass entries and drum releases |
| [10](01-Ink/QA/Pass-10.csv) | .8578 | .9483 | .9428 | Add the ensemble CC11 curve and rebalance the bridge |
| [11](01-Ink/QA/Pass-11.csv) | .8650 | .9502 | .9456 | Refine sustained tones, dynamics and the low viola line |
| [12](01-Ink/QA/Pass-12.csv) | .8658 | .9510 | .9507 | Correct the duet and pickup, smooth controller changes |
| [13 · performance](01-Ink/QA/Pass-13.csv) | **.8666** | **.9510** | **.9612** | Balance the final swell, bass changes and cello entrances |
| [Written rhythms · previous](01-Ink/QA/Notation-5.csv) | .8101 | .9284 | .8722 | Earlier notation export |
| [Written rhythms · current](01-Ink/QA/Notation.csv) | .8585 | .9467 | .9452 | Separate render of the revised notation MIDI |

### What changed musically

The duet trades a few notes between cello and upper strings. A lower supporting line now recedes into the two-part answer. Around 2:30, the low D fades earlier so the exposed upper strings can emerge. The bridge separates the drum's falling resonance from the bowed bass. In the return, the F-sharp below a standard violin's range moved to viola. The recovered 1,711 score pitches and their start and stop times are unchanged.

The spectral balance adjustment used per-track MIDI renders, estimated relative power in short windows and bounded least-squares gain estimates regularized toward unity. Those estimates guided attack velocities. A separate controller curve follows the broad ensemble envelope. The score is playable without the curve, but the sampled playback depends on it. The controller points can be edited or removed without changing a single note. The two dynamics dips at passes 6 and 8 illustrate why pitch statistics alone do not select the best playback.

### The transitions that drove the final edit

| Window | Spectrum, previous → current | Current chroma | Current envelope r |
|---|---:|---:|---:|
| 0:15–0:20 | .904 → .914 | .976 | .910 |
| 1:22–1:28 | .828 → .851 | .947 | .914 |
| 1:38–1:45 | .859 → .862 | .955 | .978 |
| 2:39–2:46 | .700 → .797 | .919 | .912 |

The held-chord window lost .0015 in chroma versus pass 5 despite better spectral and dynamic agreement. The lowest overall section spectrum is L at .7991. The least similar pitch-class profile is in P, which includes the closing resonance. Unison doublings, bass drum resonances and overlapping partials can have several plausible readings. The measurements describe these particular renders, not note accuracy or human preference. The master guided the revisions, so the comparisons are in-sample. No live orchestra read-through or iPad Logic test has been performed.

### Stereo check

The [secondary diagnostic](01-Ink/QA/Stereo.csv) was run after selecting pass 13. It uses the same recording but a different analysis. At 24 kHz it compares 1,782 active non-overlapping 125 ms blocks. Channel RMS correlations rose from .8802 to .9215 on the left and from .8700 to .9231 on the right. Cosine similarity over eight band energies per channel from 30 Hz to 10 kHz rose from .8986 to .9215. All three also improved on the written-rhythm render. This is a check on frequency balance and channel dynamics, not on phase or exact instrument positions.

### Measurement and file checks

- [compare.py](tools/compare.py) downmixes both PCM sources, resamples to 12 kHz and compares 280 ms Hann windows every 100 ms at identical timestamps. There is no post-hoc time warping. The aggregate includes 2,223 windows above the reference peak threshold of −50 dB. Quiet tails remain in the files.
- Spectrum is mean cosine similarity across 72 equal-tempered pitch bins from MIDI 30 through 101, using FFT peaks. Chroma folds those bins into 12 pitch classes. It can reward an octave error. Envelope r is the Pearson correlation of the frame-vector norms. These measures do not certify timbre, stereo imaging or individual attacks.
- [verify.py](tools/verify.py) parses the emitted MIDI and XML independently, applies written transpositions, resolves unpitched keys, joins ties, checks measure lengths and compares sounding pitch, attack and release tick. **Zero discrepancies** across all 2,189 attacks in the notation MIDI and conductor MusicXML. Each exported musical track also matched all 2,151 CC11 points. All 50 individual MIDIs, 25 part XML files and the two-hand piano XML matched their parent parts.
- Both MIDI sets preserve the pitch and velocity inventory per part. The written edition snaps to sixteenths, groups chords and normalizes releases within a single voice per staff. Performance retains timing offsets and clips repeat overlaps on the same key. The two MIDI timelines intentionally differ at note level.
- The engraver checks rendered symbol and measure counts before PDF export. All 67 PDF pages passed a nonblank music-area test. Representative pages were inspected visually. Printed rhythms and pitches are verified via the XML source, not by optical recognition of every printed glyph.
