# The instrument bench

[Cadence](README.md) · [Musical machines](Machines.md) · [Audio Engineering](../Ingenuity/Audio/README.md) · [Shared materials proposal](https://github.com/Kgray44/The-Unwritten-Lands/pull/113)

## Catalogue and behavior

The six starters are acoustic guitar, violin, concertina, wooden flute, hand drum and banjo. Each later family needs a distinct voice, playable range, handling, recognizable motion, expressive controls and proof of a use the starter cannot already serve.

| Family and planned catalogue | What distinguishes it |
| --- | --- |
| Acoustic and classical guitar, banjo, mandolin, lute, ukulele, mountain dulcimer | Pluck location, strings or courses, fretting, strum direction, chord shapes, open-string damping and attack. |
| Violin, fiddle, viola, cello, double bass | Bow speed, direction and contact, legato, plucked alternative, register and endpin support. Fiddle can be a setup and style of the same violin. |
| Harp, lyre, hammered dulcimer, hurdy-gurdy | Free strings, struck courses or crank, wheel, drones and tangent keys. Require support for large frames. |
| Wooden and concert flute, tin whistle, recorder, panpipes, ocarina | Breath, finger holes, stops, register and phrasing. A vessel flute needs a cavity model distinct from a long pipe. |
| Harmonica, clarinet, oboe, bassoon, bagpipes | Breath direction, reed attack, keywork, bag pressure and sustained drones. |
| Hunting horn, trumpet, trombone, French horn, maritime signaling horn | Lip-driven register, valve combinations, slide travel and directional projection. |
| Concertina, accordion, harmonium, portable pump organ | Bellows phase, direction-specific notes where applicable, air reserve, pedal and chord buttons. |
| Upright and grand piano, harpsichord, celesta, pipe organ, player piano | Hammer, pluck, struck plate, valve or driven action, seat, key travel, stops, pedal and damping. |
| Hand and frame drums, bass and snare drums, tambourine, cymbals, shakers, castanets, wooden blocks, complete drum kits | Surface, edge, strike position, skin tension, rattle, choke, limb and pedal constraints. |
| Bells, chimes, xylophone, marimba, glockenspiel | Bar or bell modes, suspension, mallet hardness, resonator and decay. |
| Electric guitar and bass, electronic keyboard, electromechanical piano, analog and modular synthesizers, theremin, electronic drum pads | Pickup or control source, velocity curve, proximity fields, patch routing, power, monitor and transducer. Map two theremin hands independently to pitch and level. |

An instrument definition names version, range, concert transposition, tuning layout, articulation and sample/model bindings, supported notes, realistic polyphony, physical sockets, grip, carriage, dimensions, material slots, support, voice budget and fallback. Each instance references that definition and its actual parts, setup, wear, state, appearance and history. A classifier must distinguish a measurement instrument from a musical one.

## From raw material to a personal instrument

1. Choose **Make a playable guitar** to preview compatible stock, tool, time and result. Accept one assisted operation or open the plan and change each component. Show unavailable stock, grain direction, dry or wet condition, allowable dimensions and recoverable offcuts. Reserve actual pieces and commit once with Artisan and Quartermaster.
2. Choose soundboard stock by mass per area, directional stiffness and damping. Compare spruce and cedar with the same outline. Specify back, sides, neck rigidity, fingerboard wear surface, bridge coupling, bracing, joint fit, tuners, strings and finish. Use measured properties or declared approximations. Never give a species a universal quality multiplier.
3. Alter outline, depth, sound hole, cavity volume, scale, neck dimensions, string count, materials, brace layout, pegs, gear reduction, inlay and surface finish. Check clearance, reach, contact, tension and structural limits before committing. A tuner changes payout per turn through spindle radius and gear ratio. Resolve pitch from resulting tension only with a supported tension model.
4. Audition at matched loudness. Let the player describe warm, bright, dark, mellow, rich, metallic, percussive, short or sustained character. Inspect frequency peaks, decay and uncertainty. Preserve a playable default blueprint even when an experimental design is outside the model. Distinguish an unsupported prediction from a physically impossible fit.
5. String, tune and name it. Replace a string, correct a bridge, restore a damaged action or refinish a case. Keep the original identity and version the repair. Track parts returned, consumed and recovered. A reusable blueprint shares geometry, never the maker’s actual stock, ownership or private memories.

Carry a whistle in a pocket, sling a guitar from a strap, case it for a voyage, lean it against a wall or hang it on a bracket. Place fragile instruments stably. Check space and weight for wagons, boats, stairs and cooperative lifting. A piano may need a trolley or winch. A large pipe organ is a mounted assembly. Moving or removing its support must settle occupancy and energy before transfer. Save the same object in precisely one place.

## The string bench

Use the ideal stretched string as the first test, with vibrating length L in metres, tension T in newtons and linear density μ in kg/m. For positive finite values,

$$
f_1 = \frac{1}{2L}\sqrt{\frac{T}{\mu}},\quad T = (2Lf_1)^2\mu
$$

At L = 0.650 m, T = 70 N and μ = 0.0004 kg/m the ideal fundamental is **321.792 Hz**. Holding L and μ fixed, E4 at 329.63 Hz calls for **73.451 N**. Doubling the length halves pitch and quadrupling tension doubles it within the fixture limits. Reject non-finite, unsafe or unsupported game parameters without mutating the last good setup. Do not generalize an ideal string to a stiff plate or bell. [Acoustic background on partials](https://www.phys.unsw.edu.au/jw/harmonics.html).

| Six-string fixture, low to high | E2 | A2 | D3 | G3 | B3 | E4 |
| --- | --- | --- | --- | --- | --- | --- |
| Target Hz at A4 = 440 Hz | 82.41 | 110.00 | 146.83 | 196.00 | 246.94 | 329.63 |

Offer one-action automatic tuning by default and an illustrated manual page with pegs, string, target, actual, units, valid range and sharp/flat direction. Show cents as 1200 log₂(actual/target) only when both are positive. Silence or insufficient confidence gives **no reading**. Offer chromatic meter, fork, electronic tuner, alternate tuning, custom reference pitch and temperament. Use concert pitch internally and show written pitch for transposing players. Warn when an ensemble’s reference differs. Offer a compatible part or explicit retune. Never permanently retune another person’s instrument on join.

Detuning, string wear, humidity and temperature drift are opt-in. Apply only supported material responses and bounded elapsed time. A default player can always play immediately. Log the reference, observed spectrum, decay and microphone point for comparisons. A model parameter is an estimate, distinct from a sampled measurement.

## Rendering plan

Use layered samples for violin articulations, piano velocity and resonance, drum strike families and wind attacks. Compare sample-plus-model guitar, procedural custom strings, modal bells and tines, harmonic pipe voices and oscillator/filter synthesis. Let pitch, strike and envelope matter in the sound. Use authored transitions and variation to avoid repeated identical attacks. Validate a low-cost voice against the same reference phrase before scaling to many bells. Retain tuning, tempo and identity when simplifying distant voices. Measure listening quality and CPU independently.
