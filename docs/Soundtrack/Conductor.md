# Project Conductor · Adaptive music in play

**Soundtrack subproject · Design · No game implementation claimed**

[Soundtrack](README.md) · [Catalogue](Catalogue.md) · [Cue sheet](Cue-Sheet.md) · [Listening tests](Listening-Tests.md) · [Cadence integration](../Cadence/Integration.md)

Conductor chooses when the background score accompanies a listener, which arrangement fits and how it leaves. Rain on the roof, a working mill, an approaching hazard or a friend's first note can be the most important thing in the mix. Treat silence as a complete musical choice.

## Read existing signals

| Context | Read from the owning system | Use in the score |
| --- | --- | --- |
| Place | Location, biome, indoor shelter, altitude, landmark and sustained entry | Select a compatible collection. Distinguish an old forest from a newly revealed valley. |
| Weather and time | Shared day phase, season, precipitation, exposure, storms and local air | Favour a different texture. A passing cloud should rarely change the track. |
| Travel | Activity, speed, climb, glide, flight energy, sail loading, heel and stable landing where available | Shape pulse, intensity or release. Use sustained changes and authored events. |
| Life in the world | New discoveries, prior visits, time away from home, return, building activity and meaningful machinery changes | Decide whether a first reveal or a familiar answer is earned. |
| Shared play | Nearby companions, joining or leaving, audible performances, instrument swaps and authorized backing | Offer a second line, leave space or yield the score. Friendship and solo play need complete arrangements. |
| Listener | Background mute, music level, accessible cues, recent compositions and theme families, elapsed quiet and last significant phrase | Respect preference, prevent repetition and preserve stretches of environmental sound. |

Use read-only summaries. No second wind or physics simulation. If a future signal is unavailable, omit that decision and use a neutral arrangement or silence. Do not infer an achievement, relationship or new discovery from missing state.

## Playback decisions

1. **Protect the listener.** Apply background mute and essential cue priorities immediately. Keep critical signals intelligible and respect independent player-instrument controls. A graceful tail must never defeat mute.
2. **Yield to performance.** On an audible Cadence entrance, make space immediately, then release the competing bed at the nearest safe musical boundary. Never delay a played note for this. Retain only expressly compatible, authorized backing.
3. **Keep a valid phrase.** Prefer the current phrase while its context holds. Use separate entry and exit conditions, sustained observations and per-piece cooldowns to prevent oscillation. A camera cut, brief biome crossing or quick turn does not constitute a new event.
4. **Select sparingly.** Consider eligible one-time events, sustained activity, place and history. A meaningful homecoming can outrank general exploration. Filter by asset availability, permission, authored compatibility and recent repetition. When several candidates fit, prefer the less recently heard identity. Let silence win when there is no clear reason for a cue.
5. **Commit on the audio clock.** Prepare the next legal entry, transition or ending. Check that its reason still holds before committing. Cancel stale requests after a stop, reload or change of world. Update history only for a statement actually heard.
6. **Release.** Let tails decay once. Leave a quiet interval before reevaluating. A finished introduction, reveal or landing does not automatically start another piece.

### Musical timing and failure behaviour

Use the delivered [section map](Cue-Sheet.md) as the authority for bar, beat, tempo changes, sample rate, pick-ups, shared origin, optional groups, valid combinations, exits and tail length. Treat sample intervals as start-inclusive and end-exclusive. Recheck the imported assets for leading padding and loop seams. The game reports intent. Schedule related stems on a common audio timeline independently of frame rate.

- **Layer change.** Bring in a compatible stem at the correct position in the shared phrase. A flute answer entering halfway through a piece must not play its opening pickup.
- **New section.** Use a marked transition or cadence where the harmony and pulse agree. For unrelated material, end the old cue, allow its tail and enter the new piece from silence. Do not force synchronous crossfades across incompatible metres.
- **Early departure.** Give each sustained state a short release. If a player lands, skips or starts playing, cancel an unearned climax. Use a brief clean fade when waiting for a musical exit would obscure urgent sound.
- **Streaming.** Prepare only plausible next sections. If a layer arrives late, defer to the next legal entry. If an essential asset is missing, keep a safe reduced mix or return to ambience. Avoid repeated retries on each frame. Record missed cues, active voices, stream pressure and timing against the same route with music disabled.
- **Save and resume.** Retain durable discovery and return history, relevant recent IDs and listener preferences at their proper scopes. Re-evaluate on load. Do not restore stale scheduled callbacks or replay the introduction after a reconnect. When a saved arrangement revision is unavailable, take a fresh legal entry or stay quiet.

## Kestrel in flight

[Kestrel](../95-KESTREL.md) owns aircraft state. [Living Air](../Weatherglass/Living-Air/README.md) supplies the shared atmospheric sample. Conductor consumes what the aircraft and the air already establish. The music never steers, limits speed, invents lift or modifies the stall model.

| Observed flight moment | Proposed response for 31 | Short route or interruption |
| --- | --- | --- |
| Standing near a mountain edge | Distant horn over sustained strings | Keep quiet if the player only walks past. |
| Running toward launch | Introduce inner string movement | Stop the pickup if the approach is abandoned. |
| Jump | Brief suspension | A normal jump can stay entirely unscored. |
| Wings open | Open the orchestral texture when a real flight develops | A short hop skips the large entrance. |
| Sustained glide | Bring out Wings above a steady foundation | Keep the phrase intact through ordinary steering. |
| Sustained updraft | Let upper voices climb through the next phrase | Ignore isolated vertical gusts or a momentary pitch change. |
| Dive | Intensify rhythm and percussion as energy builds | Keep wind, controls and stall cues audible. |
| Pullout | Release into brass and strings on a meaningful recovery | Do not retrigger for every pitch correction. |
| Cloud crossing | Remove dense inner parts and open space | Retain position in the phrase across rapid boundary changes. |
| Ground approach | Thin the ensemble and prepare the short exit | A renewed climb cancels the pending ending. |
| Confirmed landing | Resolve once, possibly through 35 | Skip a second cadence after a resolved 31. Release promptly on interruption. |

The four-to-six-minute concert version can contain the whole arc. A player may encounter these moments in any order. For prolonged calm flight consider 32 or 34 at a suitable later boundary. Reserve 33 for sustained fast valley travel. A spectacular view may already be working beautifully in silence.

## The room, the crew and the workshop

**Two listeners.** Shared world events may make the same cue eligible for both players. Each listener keeps their own background level, history, accessibility choices and mute. Cadence owns its ensemble clock. Never shift another person's notes to match local score playback. Resume once after the final audible performer releases and a short, tunable instrument-swap grace period expires. If no cue still fits, leave the room quiet.

**One physical performance.** Track the acoustic source and any powered speaker as paths of one performance. A door can filter the direct sound. Cutting a cable can remove the amplified path. Neither event should restart the score or add a duplicate dry note. Keep background music out of microphones by default. Playing, recording and sharing are separate permissions.

**One real machine.** In 38, 39 and 46, a stable operating state can invite a complementary rhythmic layer. A pulse may fall alongside a measured waterwheel cycle when the authored pattern fits. Let it drift away or release if the drive changes. Never force machine speed, replace fault sounds with percussion, or make every new gear another endlessly accumulating voice.

**Player controls.** Surface background level and mute independently from player instruments and environmental audio. Offer optional music frequency and reduced intensity through the normal settings system. Explain what changes and allow reset. [Open Doors](../Open-Doors/README.md) alternatives must carry essential information when all music is silent.

## Implementation sequence

| Phase | First observable outcome |
| --- | --- |
| CO01 | Read one cue map and audition an aligned entry, loop, early exit and natural tail. |
| CO02 | Move from 01 through the new-world flow to 02 and quiet exploration. Verify mute, skip and resume. |
| CO03 | Walk a forest boundary twice. Preserve ambience, meaningful reveals, memory and calm intervals. |
| CO04 | Exercise the flight, sailing and workshop cases without altering the simulations or obscuring their sounds. |
| CO05 | Yield to an actual duet, preserve separate listeners and resume once after an interruption. |
| CO06 | Repeat the [listening routes](Listening-Tests.md) with unavailable layers, device changes, save/reload, accessibility settings and measured performance in the target build. |

Track each phase separately from editorial approval. A prepared audio file proves only the asset exists.
