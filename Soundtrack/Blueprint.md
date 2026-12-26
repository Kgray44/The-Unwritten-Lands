# Project Symphony · Recording and score workflow

**For the remaining 46 tracks across five albums, capture the playable score before printing audio.** Track 01 shows how much work a stereo-only passage creates. A future take should arrive with everything needed to edit a single attack and audition it in context.

Use the [production checklist](../docs/Soundtrack/Production.md) and copy the [cue sheet](../docs/Soundtrack/Cue-Sheet.md) for each new composition. Take the permanent ID from the [catalogue](../docs/Soundtrack/Catalogue.md). For game editions, deliver the marked transitions required by [Conductor](../docs/Soundtrack/Conductor.md).

## Start a cue

Give the song a permanent number. Keep album, display title, game location, intended trigger, owner, arrangement revision and approval date in its brief. Record whether the ending rings out, loops or hands off to another cue. Album sequencing can change independently of file IDs.

1. Save the original DAW session and an unmixed multitrack export. Keep tempo, meter, pickups, tuning, marker names and any pre-roll. Export a full Type 1 MIDI and each part from the same zero, including silences. Keep controller lanes, expression, pedal, keyswitches and articulation definitions in the production archive.
2. Print dry individual tracks, consistent family stems, effects returns, a stereo mix and a lossless master at one sample rate. Include the tail. Record patch names, sample-library revisions, licensing, routing and gain. Keep restricted libraries out of Git. Where available, archive generated material as separate takes and stems alongside the edit decisions.
3. Make a revision log with old and new seconds, source regions, cut lengths and fades. For each splice, measure several beats on both sides. Test the incoming pickup, bass attack and decay against the pulse. Mark intentional pauses and half bars. Recalculate every subsequent position after each insert or removal.
4. Once approved, hash the master. Keep it read-only. Preserve a tagged listening copy, signed-off cut list and the exact source MIDI corresponding to that mix. The performance file here carries notes, tempo and controller 11 expression. Preserve richer production MIDI separately whenever available.

## Build the editable edition

Use a new folder for each song. Work from the **Soundtrack** directory in a Python 3.12 environment with the pinned [dependencies](requirements.txt). The first two steps below are **only for restoring track 01 from source**. They overwrite local note edits. Skip them to build directly from the checked-in tables.

```powershell
python tools/recover.py
python tools/shape.py 01-Ink
```

The first script imports [the old arrangement](01-Ink/Source/Pre-edit-V.mid) and [tempo source](01-Ink/Source/Tempo-IV.mid), applies the edit log and adds the three scene transcriptions. The second applies the saved [gain curve](01-Ink/Source/Gain.csv) from pass 3 once, then restores the approved-cut transcription revisions from [performance velocities](01-Ink/Source/Performance-edits.csv) and [scene notes](01-Ink/Source/Scene-edits.csv). This preserves the old recovery path while reproducing the final events.csv. The independently stored expression.csv stays in place. Use the regular build after manual edits. For a fresh stereo-only passage, inspect the isolated take first. For example, run `python tools/listen.py take.wav 1 8 .12` to print peak candidates from 1 to 8 seconds. Compare adjacent windows, test octaves and identify attacks before assigning instruments. A harmonic is not necessarily a second player. Preserve alternate readings in notes and mark uncertain events.

The regular build is independent of the original libraries and master.

```powershell
python -m pip install -r requirements.txt
python tools/build.py 01-Ink
python tools/engrave.py 01-Ink
python tools/verify.py 01-Ink
python tools/pack.py 01-Ink
```

- [song.json](01-Ink/song.json) defines the title, key, fifths, display order and optional two-hand piano IDs. Use a unique directory per song. The order must contain every active track once.
- [parts.csv](01-Ink/parts.csv) maps one stable numeric ID per staff to a name, abbreviation, clef, written shift in semitones, MIDI channel (1–16), zero-based program, sample path fragment, gain and pan. Pipe each DAW part separately. Shared GM channels have port metadata.
- [bars.csv](01-Ink/bars.csv) uses absolute seconds, optional rehearsal labels and the number of eighths. Include an end row after the last bar. In an expressive passage, map beats manually first. This edition uses a bar-average tempo with real offsets preserved on the performance attacks.
- [events.csv](01-Ink/events.csv) records part, sounding start/stop seconds, MIDI key, attack velocity and evidence class. Correct the source rows, regenerate both editions and run the verifier. Changing only a PDF or only one MIDI silently breaks later revisions.
- The current template supports this ensemble, 6/8 and 3/8, D-major spelling, the listed transpositions and percussion map, and one rhythmic voice per staff with chords. For other meters, keys, tuplets, polyphonic voices, instrument IDs, or unusual articulations, adapt the grouping, spelling, renderer and checks first. Split independent lines onto distinct staves. Avoid forcing all 47 songs into the first arrangement.
- The optional [expression.csv](01-Ink/expression.csv) is an ensemble-wide CC11 curve. Each row contains increasing wall-clock seconds and an integer from 0 to 127. The builder encodes it into all full and individual tracks. It is separate from note velocity. A different song needs its own automation.
- The ZIP is the tracked distribution of individual parts. Regeneration writes a local Parts folder. Published SHA-256 values describe one release. PDF metadata and ZIP timestamps can change on regeneration. Compare musical content with the verifier.

## Audition and revise

For the track 01 test renderer, point the second argument at a local sample root. [libinfo.json](tools/libinfo.json) lists sample paths relative to that root and their tuning metadata. Use the matching local files with [these credits](01-Ink/Credits.txt). The reference setup used VSCO-2-CE at 4403009, VCSL at c1ea7bc, tonejs-instruments at 622c2f1, and MAIR at ef37a42. The hall directory contains Main_ORTF_M01_S11_FL.wav and Main_ORTF_M02_S11_FR.wav. The sampled playback is one interpretation. It uses the same family's flute sound for the high whistle, separate drum tuning, attack offsets and synthesized reinforcement of some bowed, drum and exposed wind tones. The script does not load the master.

```powershell
python tools/render.py 01-Ink/Performance.mid SampleRoot Scratch/Performance
python tools/compare.py Approved.wav Scratch/Performance 01-Ink/bars.csv
python tools/render.py 01-Ink/Notation.mid SampleRoot Scratch/Notation
python tools/compare.py Approved.wav Scratch/Notation 01-Ink/bars.csv
```

Substitute the real local paths for SampleRoot and Approved.wav. A DAW bounce named play.wav in either output folder also works for comparison. Preserve the same starting sample and length. Keep the original lossless PCM for this step. MP3 padding can move the comparison by tens of milliseconds.

For a new arrangement, use an expendable copy of the song folder to try the expression fit. After compare.py, run `python tools/expression.py SongCopy Scratch/Performance/inspect.npz` once on an unautomated performance. It writes a bounded, smoothed curve centered near CC11 value 78. Rebuild, rerender and compare. The optional `--refine --smooth` flags require the previous curve and its corresponding new render. Applying a correction to the wrong iteration can exaggerate the dynamics. Preserve good results and check for pumping by ear. The historical curve in Track 01 uses successive audition passes, so use the saved values for a faithful reproduction.

For an additional stereo test, run `python tools/crosscheck.py Approved.wav Scratch/Stereo.csv Before=Scratch/Before/play.wav After=Scratch/After/play.wav`. This measures left and right dynamics and eight broad frequency bands. Keep the basic comparison code unchanged across a revision.

1. Check melody and bass in isolation before adding inner voices. Compare overlapping notes, rests, shaker tails, percussion and held releases. Play the whole file on the intended instruments. Check three to four bars before and after each handoff with and without a click.
2. Review each section separately. If chroma looks strong and spectrum looks weak, check octaves, overtones and bass. If the envelope is weak, check pickup placement and release lengths before changing gain. Fit levels only after the notes are stable. Save the old and new measurements. Reject changes that improve the aggregate by sacrificing the theme.
3. Verify every player MIDI, transposition, percussion key, tie, pickup and printed measure. Inspect dense pages, page turns and rests. Have a player check breath, reach, divisi and practical tempo. Record unresolved readings and human approval separately.
4. Deliver score, parts, MIDI, audition, credits, revision history, bar map, comparison tables and checksums in one PR. Record loop and exit points in samples if required. A later runtime pass must test the cue in context with dialogue, environmental audio, interactive music, mute, save and resume. Keep that status separate from musical approval.
