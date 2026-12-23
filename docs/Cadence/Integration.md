# Cadence integration · One performance in one world

[Cadence](README.md) · [Expansion contracts](../43-EXPANSION-INTEGRATION.md) · [Player and network](../04-PLAYER-NETWORK.md) · [Audio Engineering](../Ingenuity/Audio/README.md) · [Field tests](Field-Tests.md)

## Boundaries to preserve

This is a design contract. Names below describe responsibilities and logical records, not existing engine types. Open proposals are coordination references. In particular, [the living world guides](https://github.com/Kgray44/The-Unwritten-Lands/pull/115) include [Resonance](https://github.com/Kgray44/The-Unwritten-Lands/blob/65d60b58ecfd30391afdba59e04269dd8f2c7138/docs/Resonance/README.md). [First snow](https://github.com/Kgray44/The-Unwritten-Lands/pull/116) covers Keepsake, Equilibrium, Tailor and Daedalus. Coordinate shared memories, energy accounting, wearable straps and blueprint access there. Confirm their admitted versions before integration.

| Partner | Exchange and authority |
| --- | --- |
| Genesis Core, Continuum and Fellowship | Core owns world authority, player identity, permission checks, time mapping, save transactions, network admission, integration and publication. One performance record, no second profile database. |
| [Ingenuity](../41-INGENUITY.md), [physical construction](../45-PHYSICAL-ENGINEERING.md), Audio Engineering and Equilibrium | Send note requests and configuration. Receive actual strikes, travel, drive limits and approved signal routing. One settlement per interval, no conversion of a DSP envelope to free physical work. |
| [Keystone](https://github.com/Kgray44/The-Unwritten-Lands/pull/113), [Artisan](https://github.com/Kgray44/The-Unwritten-Lands/pull/102) and [Quartermaster](https://github.com/Kgray44/The-Unwritten-Lands/pull/100) | Reference canonical materials, real part identities, provenance, custody and units. Do not define another kind of wood, wire or string. Check the [AT07 implementation](https://github.com/Kgray44/The-Unwritten-Lands/pull/103) before extending the wind harp. |
| [Embodiment](../20-EMBODIMENT.md), [Touchstone and Traverse](https://github.com/Kgray44/The-Unwritten-Lands/pull/107), Free Gaze and Field Camera | One equipment and seat reservation, signed contact intents, pose cues and interruption path. Camera cuts never retrigger notes. Keep photos and personal history under their original permissions. |
| [Wayfinder](../53-WAYFINDER-II.md), [World Rules depth](https://github.com/Kgray44/The-Unwritten-Lands/pull/114) and accessibility | Native equipment wheel, manuscript, remapping, pressure-free defaults, hearing alternatives and settings help. Preserve ink animation and plain accessible text. |
| [Environment](../15-ENVIRONMENTAL-SIMULATION.md), [Instrumentation and Control](https://github.com/Kgray44/The-Unwritten-Lands/pull/110), Solstice, Resonance and Soundtrack | One wind, water and calendar sample. Trigger from actual measurements. Publish instrument sound, receive propagation and request a musical transition. Never double-play a background stem and its foreground copy. |
| [Homestead](../40-HOMESTEAD.md), Hearth, [Driftwood](../42-DRIFTWOOD.md) and [Under Sail](https://github.com/Kgray44/The-Unwritten-Lands/pull/99) | Support, seat, cargo mass, vessel control, relative motion and room openings. Check the actual permitted crew route before promising an onboard concert. |
| Echoes, Keepsake, [Field Journal](https://github.com/Kgray44/The-Unwritten-Lands/pull/112) and blueprint sharing | Reveal a page, attach a permitted performance memory and preserve creator credit. Pattern copies never mint a physical instrument, reveal secret locations or unlock a private take. |
| Optimization, Fidelity, Quill and endurance testing | Expose clock, active sources, voice steals, packet lateness, cue/contact error and load in developer tools. Degrade presentation independently of authoritative state. |

## Data that must survive a revision

| Record | Stable contents | Lifecycle |
| --- | --- | --- |
| Instrument definition and instance | Definition version, range, material and articulation references, tuning, parts, setup, wear, owner, custody, anchor, attached graph and history IDs | Transfer atomically between inventory, performer, seat, mount and cargo. Preserve identity on repair. |
| Composition and arrangement | Creator, attribution, access, parent revision, ticks, notes, controls, role constraints, meter, tempo, tuning, section/pass map, substitutions and asset manifest | Immutable published revisions, private drafts and non-destructive forks. Bounded and validated before use. |
| Performance | Session epoch, anchor, roster, permission revision, part map, device links, section, pending transitions and event sequence | Replicated while active. Reconnection takes a snapshot. Cold start with human input released. |
| Take or medium | Source revision, permitted performer events or render references, scope, timing adjustments, physical medium and provenance | Separate private storage. Save references and integrity metadata with independent quota and recovery. |
| Machine | Topology revision, physical state, drive, program ID, angular position, winding or media time and last crossing | Advance through approved simulation. Reconcile on re-entry. No stale control messages after power loss. |
| Discovery and memory | Piece, source, session, date, selected credited players and separately authorized journal links | Idempotent writes. Preserve the record when a photo, device or optional asset disappears. |

Write new data through versioned Core extensions. Migrate older worlds to an empty catalogue of player creations and usable starter definitions. Distinguish an authored starter from one actually discovered. Keep scores, sample banks and recordings out of small journey checkpoints. Validate immutable media before publishing references. On interruption retain the prior complete manifest. A missing voice permits an identified substitute. A missing private recording remains unavailable. Never silently replace one with the other.

## Candidate Unreal path

Prototype [Quartz](https://dev.epicgames.com/documentation/unreal-engine/overview-of-quartz-in-unreal-engine?lang=en-US) for local musical scheduling and [MetaSounds](https://dev.epicgames.com/documentation/en-us/unreal-engine/metasounds-the-next-generation-sound-sources-in-unreal-engine) for voice graphs. Check actual installed modules and target support for MIDI, modulation, native audio processing and packaged devices. Neither a local scheduler nor a voice graph establishes multiplayer synchronization. Test the clock bridge and device timestamps independently.

1. Admit input on the appropriate world or personal authority. Translate human performance, authored score and actual mechanical events to one bounded timestamped command format. Include generation, source, note instance, tick or target frame, articulation, expression, tuning, position reference and permission scope.
2. Resolve score, grants and asset references outside the audio callback. Prefetch likely entries, reserve essential voices and atomically publish a bounded plan. Separate audio commands from renderer and animation frames. Reject expired commands. Reserve a stop path even with a full queue.
3. Render samples, synth or physical voices to dry stems. Route only authorized sends through the [signal graph](../Ingenuity/Audio/Systems.md). Spatialize direct acoustic radiators and cabinets at their actual positions. Prevent accidental duplicate monitoring. When a pickup is disconnected the quiet string may still be physically audible.
4. Apply room paths, accessible controls, protected output and source-specific meters. Feed presentation a timestamped pose and cue stream. Predict contact within the animation budget. Never read mutable actor state or synchronously stream media in an audio callback.
5. After device change, flush the old generation, rebuild the sample mapping at the new rate, reacquire active session state and enter safely. Provide captions and visible input even with audio output absent. Do not mark the listening test passed without an audible check.

## World and mix tests

Use a dry reference phrase in a meadow, woodland, snow-covered forest, wooden cottage, stone hall, cavern, valley and vessel cabin. Compare obstruction, reflections, lingering tails, opening a door and crossing the waterline where supported. Keep source position stable during a turn or camera change. Propagation delays have one owner per path. Do not let a change in listener position alter score time or the hearing of another performer.

Early fixtures may substitute a host clock, test emitter or approved material preset. Label each substitute, show what failed without it and name the remaining integration exercise. Keep ordinary exploration, saves, gesture cancellation, field photography, campsite building, paddle control and workshop wiring functional. Core coordinates shared changes under [tangible progress](../34-TANGIBLE-PLAYABLE-PROGRESS.md) and [productive execution](../44-PRODUCTIVE-EXECUTION.md).
