# Songs Around the Fire · Field tests and handoff

[Cadence](README.md) · [Ensemble](Ensemble.md) · [Studio](Studio.md) · [Audio bench](../Ingenuity/Audio/Bench.md)

**Test plan, 22 December 2026.** Every result starts unrun. Record the smallest proven route, remaining substitutions and actual failures. Keep design, portable test, native editor, package, network and owner acceptance separate.

## First return to build

Begin with a short original guitar solo and a complementary violin reply. Use the [96 BPM fixture](Ensemble.md#timing-contract). Establish a deterministic timeline and offline render, then let a player equip and play with ordinary controls. A second real client joins during bar four. Capture what both people hear before and after, including a mid-note stop. A simulated peer can establish scheduling, never the shared gameplay claim. Publish a useful solo return independently if the network path is pending.

### Complete first evening

1. Enter an ordinary supported campsite using a fresh profile. Find the instrument, play one recognizable phrase and stop without opening settings. Repeat on controller with toggle, no mouse, remapped controls and minimal HUD. Record prompts, accidental actions and time to first note.
2. Run the six-by-six [starter matrix](Songbook.md#the-first-six). Inspect pickups, breath, finger travel, rests, ending, identity and seam. Record each unsupported pairing. Show which line the drum carries.
3. Join mid-phrase with a second instrument. Switch the lead during a sustained note. Remove the founder, rejoin, add duplicate instruments, then try an all-percussion group. Confirm intentional rests, one attack per event and a complete remaining part. Approach a second nearby performance and explicitly choose between them.
4. Sit on uneven ground, stand, walk and move to an exposed deck. Transfer the helm first. Inspect straps, bow contact, bellows, keys and drum hits from both cameras. A listener walks ashore. Interrupt for a fall, rescue and dismount. Verify a safe equipment state and uninterrupted remaining group.
5. Hear the soundtrack yield and return. Let a friend listen, decline a dance, join later and cancel it. Take a clean photograph. Mute one player locally and confirm no other mix changes. Change Music depth without disturbing navigation, speaker design or the partner.
6. Stow the instrument, save, fully quit and return. Recover the same instrument, score, tuning and private references. Verify that hands, microphone and human performers begin inactive.

## Qualification ledger

| Exercise | Pass evidence |
| --- | --- |
| CD01–03 · Offline timing | Render 44.1 and 48 kHz reference impulses, 128 and 512 frame buffers, irregular render updates and 30/60/120 FPS. Proposed tolerance ±1 frame of audio for a supported scheduled impulse after declared fixed latency. Verify exact tick continuity for pickup, repeated seam, tempo change and pause. |
| CD04–06 · Network | Record both clocks and actual onsets for a pair and a larger declared group. Exercise 0/60/150 ms round-trip profiles, variable jitter, 2% loss, duplicate and reordered events, a late snapshot, host departure and a 30-minute loop. Report median, p95 and worst error. Initial target at 60 ms RTT is p95 ≤20 ms between scheduled direct attacks after aligning capture clocks and excluding deliberate room travel. Report missed entries separately. |
| CD05 · Presence | Capture near and distant seated, walking and afloat play. Compare visible contact with onset for short attacks at normal speed and frame by frame. Aim within one rendered frame for predictable strikes. Report unconstrained live-note approximation separately. |
| CD07–08 and CD14 · Live playing | Measure local key-to-sound and remote delay with device, sample rate, monitoring mode and clock uncertainty. Run [the pedal test](Studio.md#the-pedal-test), free notes against automatic harmony, sustain through tempo changes, record, edit, undo, change device and recover. Save the raw take. |
| CD09–10 · Making | Build two comparable instruments, change only one parameter and audition blind at equal level. Match the ideal string to ±0.01 Hz numerically, then measure actual output, damping and uncertainty separately. Reject invalid tension and a conflicting transfer without losing the string. |
| CD11 · Space | Measure level and timing at 1, 25 and 100 m in dry, Hybrid and Physical cases. Log configured delay and actual first arrival. Compare the same piece inside and outside an opened door. Verify no second propagation pass. |
| CD12–13 · Machines | Compare the pinned box at normal and half speed, save at the chord, stall, resume and remove supply. Test organ wind loss, harp shelter and the [powered cabinet](../Ingenuity/Audio/Bench.md). Check energy and event counts independently. |
| CD15 · Heritage | Repair the village piano, give an authorized box to a friend, reopen with one missing photo and confirm that author, notes, original custody and private history remain distinct. |
| CD16 · Access and consent | Decline recording, revoke mid-effect, block a player, mute machines, fill local storage, send an invalid score and load an older save. Check alternate cues, text size, one-hand mode, unsupported hardware, reduced motion and no unintended recording. |
| CD16 · Endurance | Run a representative session and a stress case with eight players, automated bells, weather and repeated room changes. Record p50/p95/p99, worst callback, voice count, memory growth, underruns, network bytes, edit cost and recovery. Publish measured capacity only. |

## What to return

Give the exact revision, controls, location and prerequisites. Attach cleared comparison audio, time-aligned video when motion matters, event and timing traces, actual versus expected, failed cases, fallback behavior, performance cost, asset provenance and the next ordinary action a player can try. Exclude private takes and device identifiers. Record separate judgments for musical coherence, instrument feel, social comfort and visual acceptance. A metronome trace cannot establish that two people enjoy the duet.

**Core handoff.** Admit the smallest compatible input, authority and audio interfaces. Confirm shared roots and asset ownership first. Cadence can prove score, entry and expressive behavior with original source material. Ingenuity can prove the bench from a known source without waiting for every instrument. Reconcile the two tracker rows separately, keep independent releases moving and record unverified seats, rooms, drivers and operating systems. No packaging request follows from this document.
