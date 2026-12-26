# Where the Ink Begins

**The Unwritten Lands · Project Symphony · 01 of 47 · Concert Edition V.3**

[Project Soundtrack](../docs/Soundtrack/README.md) · [Complete catalogue](../docs/Soundtrack/Catalogue.md) · [Next composition · First Breath](../docs/Soundtrack/First-Breath.md)

**Transcription revision 2** includes 2,189 attacks and an editable MIDI expression curve. The original V.3 recording is unchanged. To compare, listen to the duet at 1:11, the strings at 2:30 and the bridge at 2:39, then the quiet return at 3:10.

The approved theme runs **3:46.756**. The score is a study edition of that specific cut. The master remains the listening reference. The playable orchestra below is a reconstruction for editing and rehearsal.

| I want to… | Open |
|---|---|
| Hear the approved theme | [Approved-V3.mp3](01-Ink/Approved-V3.mp3) |
| Hear the MIDI played through samples | [MIDI-Playback.mp3](01-Ink/MIDI-Playback.mp3) |
| Change a note in Logic | [Performance.mid](01-Ink/Performance.mid) · 25 tracks plus conductor |
| Read all the staves together | [Conductor.pdf](01-Ink/Conductor.pdf) · 14 oversized pages, written pitch |
| Edit the engraving | [Conductor.musicxml](01-Ink/Conductor.musicxml) |
| Play the exact printed rhythms | [Notation.mid](01-Ink/Notation.mid) |
| Hand out individual parts | [Parts.zip](01-Ink/Parts.zip) · 25 sets of PDF, MusicXML and both MIDIs, plus a combined piano PDF and MusicXML |
| Find a bar or trace a note | [Bar starts and cues](01-Ink/bars.csv) · [Events](01-Ink/events.csv) · [Instrument map](01-Ink/parts.csv) · [Cuts](01-Ink/cuts.csv) |
| Review the comparison or build the next song | [Evidence](Review.md) · [Production workflow](Blueprint.md) · [Credits](01-Ink/Credits.txt) |

On GitHub, open a file and use **Download raw file**. Unzip the parts before importing. Keep [the credits](01-Ink/Credits.txt) with distributed audio.

## Editing in a DAW

1. Open the performance MIDI as a new project with its tempo and meter map. Leave automatic quantization off. Keep MIDI CC11 (expression) enabled. Both editions carry the same editable ensemble curve on every part, including individual files. Assign each track its own instrument to avoid shared controller messages. The test player interpolates linearly, while a plug-in may smooth or scale its controller data differently. Check that bar 10 lands at 18.274 s and bar 85 at 164.500 s. If the project plays at one constant tempo, reimport the conductor track.
2. Route tracks by name to separate instrument strips. The file uses port metadata for shared General MIDI channels. If an importer merges channels, import the matching individual files from bar 1, preserving leading rests. Use a separate percussion patch for tracks 17, 18, 19 and 25. General MIDI is a starting point. The sample and level choices used for the test are in parts.csv.
3. Keep a muted reference on its own audio track. Align the audio by a clear attack, allowing for MP3 encoder delay. Loop a few bars at a time and alternate the solo buttons. Avoid playing both mixes together during evaluation.
4. For the printed version, edit MusicXML or the canonical event table and regenerate. Only one MIDI set should be audible at a time. Replacing a MIDI note does not remove its sound from the approved stereo file.

## Listening map

Rehearsal names are editorial handles for this score. Bar numbers start at one. The last CSV row marks the end of the recording.

| Cue | Bar | Clock | Listen for |
|---|---:|---:|---|
| A | 1 | 0:00.000 | High whistle, quiet lower answer and piano pickup |
| B | 10 | 0:18.274 | First clear piano statement |
| C | 18 | 0:38.299 | Flute enters the foreground |
| D | 26 | 0:55.466 | Flute phrase ends high, then harp and the duet pickup |
| E | 34 | 1:11.191 | Cello and high answer from the second scene |
| F | 42 | 1:25.981 | Return to the scored ensemble |
| G | 49 | 1:38.624 | Held sonority, last shaker stroke and breath |
| H | 51 | 1:44.254 | Faster string motion and bass foundation |
| I | 59 | 1:57.669 | Piano, string layers and percussion |
| J | 67 | 2:10.397 | Last scored ascent into the long stereo scene |
| K | 75 | 2:25.714 | String response and high line, then the harp bridge |
| L | 85 | 2:44.500 | Full scene, without the discarded piano overlay |
| M | 93 | 3:00.286 | Low pulses and widening upper strings |
| N | 98 | 3:10.636 | Retreat into the high answer |
| O | 100 | 3:15.368 | Handoff into the piano return |
| P | 109 | 3:40.259 | Closing piano and glockenspiel, then the hall tail |

## Reading the parts

The 25 staves represent editable layers. Several can belong to one player or section. The two piano hands also have a combined part. Assign divisi or additional desks when overlapping string layers require it. The scene instruments describe plausible roles in a stereo recording. The high whistle can be covered by piccolo, sounding an octave above written pitch.

The conductor score uses written pitches. Guitar and both bass staves sound an octave below the page, glockenspiel two octaves above, and horn in F a fifth below. MIDI uses sounding pitches. The score uses D major with accidentals, mostly 6/8, and 3/8 at measures 9 and 83. These short measures are editorial solutions to the pickup and bridge. Tempo marks give the dotted-quarter pulse at cues. Use the MIDI map for the continuous changes. Printed dynamics summarize MIDI attack velocity. The [expression curve](01-Ink/expression.csv) shapes sustained playback between attacks. They leave phrasing and bowing to the musicians.

Drum staff positions from low to high are F4, A4, B4, C5, D5 and E5 for MIDI keys 36, 43, 45, 47, 48 and 50. The separate shaker and cymbal staves use crossed heads on C5 and E5 for keys 70 and 49. These are unpitched sounds. The final rest allows the room to decay.

The theme is approved. The transcription still needs human performance review, particularly the inner voices in E and K through N. No runtime music system, game build or automatic transition behavior is claimed here.
