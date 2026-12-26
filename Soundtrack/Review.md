# Track 01 · How close is the reconstruction?

**The strongest evidence is the saved score.** Of 2,181 attacks, 1,711 retain the pitch of a pre-edit Concert V note. One shaker attack comes from the edit record. The other 469 are readings of generated stereo material, including 188 prominent pitches and 281 inferred supporting events. The underlying instrument identities, articulations and doublings in the three stereo scenes cannot be recovered with certainty. A whistle represented by a flute sample, for example, will have different attacks and breath noise.

## What survived the edits

The [pre-edit MIDI](01-Ink/Source/Pre-edit-V.mid) contains 1,799 attacks across 19 parts. The [cut list](01-Ink/cuts.csv) records 20 muted introduction notes, 53 heavily gated guitar notes, two descending flute notes and 13 piano overlay notes. The gates were audio fades. Treat the binary retain/remove choice near their edges as an interpretation. The reconstruction preserves the other plucked layers, extends the final high flute note, lengthens the ensemble hold, softens the shaker and carries one extra hit into the release.

The [recovery script](tools/recover.py) documents the timing offsets and handwritten scene traces. The timeline uses the earlier tempo track plus the edited transitions. Original source times in cuts.csv and trace times inside the 92-second generated take differ from the final wall clock in events.csv. An attack in the latter is in seconds from the start of V.3. The source column distinguishes score, edit, heard and inferred. All velocities are playback decisions.

## Full-length playback tests

The reference was the approved 48 kHz, stereo, 24-bit PCM master with 10,884,298 frames. Its SHA-256 is `6cccde69dd3461563ce3c4147699faecd7aaa5e9705a95bf648125f5b1ee0a2d`. The PR carries the existing MP3 listening copy. The lossless master stays in the production archive.

Each pass decoded the saved MIDI, sounded the notes with multisamples and rendered stereo PCM at 32 kHz. The player uses track ID, pitch, velocity, duration, tempo, the supplied patch table and separate room responses. No master audio, rendered stems or generated scene clips enter the player. The comparison and later gain fitting use the master separately. MP3 encoding happens after the PCM render. The final performance MIDI is 226.756219 seconds, about 0.01 ms longer than the master. Matching total length alone says nothing about internal alignment.

| Run | Spectrum | Chroma | Envelope r | Change under test |
|---|---:|---:|---:|---|
| [0](01-Ink/QA/Pass-0.csv) | .7661 | .9169 | .6727 | Initial score plus scene traces |
| [1](01-Ink/QA/Pass-1.csv) | .8035 | .9305 | .6827 | Pickup and duet corrections, cello sample, supporting voices and track balance |
| [2](01-Ink/QA/Pass-2.csv) | .8080 | .9273 | .7999 | Scene dynamics, tuned drum playback and reinforcement under the bowed bass |
| [3](01-Ink/QA/Pass-3.csv) | .8104 | .9295 | .8062 | Release bass earlier, bring out the whistle return and leave more piano decay |
| [4](01-Ink/QA/Pass-4.csv) | .8105 | .9297 | .8714 | Smooth, bounded note-velocity correction against run 3 |
| [5 · performance](01-Ink/QA/Pass-5.csv) | .8105 | .9297 | .8718 | Refine the fade at 3:10.6–3:15.4 |
| [Written rhythms](01-Ink/QA/Notation.csv) | .8101 | .9284 | .8722 | Separate complete playback of the notation MIDI |

Run 1 scored slightly higher on chroma alone. Run 5 better preserves register and the overall rise and fall. The last pass specifically raised the short N section's envelope correlation from −.078 to .180 while its spectral score slipped from .730 to .725. Further blanket velocity fitting risks flattening individual lines. The next useful evidence would be isolated scene stems or a musician checking that passage.

### The transitions that drove the final edit

| Window | Spectrum, first → final | Final chroma | What remains |
|---|---:|---:|---|
| 0:15–0:20 | .884 → .904 | .968 | Soft overlapping tails around the pickup |
| 1:22–1:28 | .754 → .828 | .929 | End of the duet is ambiguous under the new entrance |
| 1:38–1:45 | .762 → .859 | .957 | Sampled sustain and hall decay differ from the master |
| 2:39–2:46 | .661 → .700 | .906 | Drum pitches and bowed bass compete below the harp |

The least certain large section is L, at .676 spectrum. The dynamics within H and N still correlate weakly even though the full-song envelope improved. In dense passages, nearby octaves, bass drum resonances and held string partials can all plausibly explain the same peak. Do not interpret these numbers as note accuracy, human preference, or an independent validation set. The same theme guided the refinements. There has been no live orchestra read-through or on-device Logic test.

### Measurement and file checks

- [compare.py](tools/compare.py) downmixes both PCM sources, resamples to 12 kHz and compares 280 ms Hann windows every 100 ms at identical timestamps. There is no post-hoc time warping. The aggregate includes 2,223 windows above the reference peak threshold of −50 dB. Quiet tails remain in the files.
- Spectrum is mean cosine similarity across 72 equal-tempered pitch bins from MIDI 30 through 101, using FFT peaks. Chroma folds those bins into 12 pitch classes. It can reward an octave error. Envelope r is the Pearson correlation of the frame-vector norms. These measures do not certify timbre, stereo imaging or individual attacks.
- [verify.py](tools/verify.py) parses the emitted MIDI and XML independently, applies written transpositions, resolves unpitched keys, joins ties, checks measure lengths and compares sounding pitch, attack and release tick. **Zero discrepancies** across all 2,181 attacks in the notation MIDI and conductor MusicXML. All 50 individual MIDIs, 25 part XML files and the two-hand piano XML matched their parent parts.
- Both MIDI sets preserve the pitch and velocity inventory per part. The written edition snaps to sixteenths, groups chords and normalizes releases within a single voice per staff. Performance retains timing offsets and clips repeat overlaps on the same key. The two MIDI timelines intentionally differ at note level.
- The engraver checks rendered symbol and measure counts before PDF export. All 67 PDF pages passed a nonblank music-area test. Representative pages were inspected visually. Printed rhythms and pitches are verified via the XML source, not by optical recognition of every printed glyph.
