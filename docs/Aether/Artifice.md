# Artifice · A workshop powered by Aether

[Project Aether](README.md) · [First Light](First-Light.md) · [Field tests](Qualification.md) · **Design · 27 December 2026 · Playtests NOT RUN**

Use [Ingenuity](../41-INGENUITY.md) for assembly and [physical engineering](../45-PHYSICAL-ENGINEERING.md) for engagement. A player can pick up, place, route, misalign, measure, repair and remove the parts. A diagram helps explain a working installation. Each connection still needs actual geometry, contact, access and a rated path.

## A working circuit

```mermaid
flowchart TD
    A[Local field] --> B[Collector]
    B --> C[Crystal capacitor]
    C --> D[Regulator]
    D --> E[Distribution]
    E --> F[Lanterns]
    E --> G[Workshop machinery]
    E --> H[Charging station]
    E --> I[Garden ward]
    H --> J[Personal staff]
```

| Part | What to build and inspect |
| --- | --- |
| Aether collector | Position an aperture in a measured field. Compare extraction rate, overlap and recovery |
| Crystal capacitor | Mount finite storage. Inspect charge, leakage, maximum rates and heat |
| Resonant coil | Wind, align and tune paired components. Coupling falls with poor alignment or separation |
| Aether conductor | Route wire or inlay between actual terminals. Inspect length, joins, continuity and loss |
| Flux regulator | Set rate, priority and response. Show clipping and safe shutdown |
| Arcane transformer | Match operating bands and path limits. Account for conversion losses |
| Resonance sensor | Sample nearby activity and expose a timestamp, scale and validity |
| Conversion chamber | Couple a magical input to a supported electrical, thermal, fluid or mechanical port |
| Rune controller | Combine bounded logic, thresholds, delays and interlocks through existing controls |
| Enchantment bench | Secure the object, preview a pattern, measure its load and commit a binding |
| Stabilizer | Dampen fluctuations with finite storage or dissipation. Show the cost |
| Discharge rod | Carry excess to a permitted sink within its rating. Refuse a missing or saturated sink |

## Lamp and charger

Fit a collector beside the watermill and a removable crystal on a bracket. Run a branch to a lantern and another to a staff cradle. Ease the regulator down until the charger slows. Disconnect the lamp and read the spare capacity. Rotate a coil, observe the extra loss on the [scope](Resonance.md#the-magical-oscilloscope) and correct it. An open circuit should be distinguishable from an empty crystal.

For an isolated ten-second trial, deliver 60 W after collector losses, spend 15 W on light and send 35 W to a charger at 80% efficiency. With a lossless distribution fixture and room in both stores, expect 600 J in, 150 J to light, 280 J added to the staff, 70 J charging loss and 100 J added to the buffer. Fill both stores and repeat. Curtail collection or use a measured safe sink. A duplicated terminal must never multiply the 600 J.

A controller can reserve enough charge to lower a load before powering the greenhouse. Offer physical isolation, a manual release and a plain-language fault trace. A failed sensor has an unknown reading. Zero is a valid measurement. Long-lived devices obey [Continuum](../Continuum/README.md) time and a bounded supply even if nobody watches.

## Machines worth building

| Experiment | Interaction that makes it convincing |
| --- | --- |
| Following lantern and illuminated footpath | A traveling light steers around branches. Presence turns fixed lamps on in sequence without tracking a private journal |
| Self-warming greenhouse and weather-responsive garden dome | A sensor calls for heat or protection. Diverted rain reaches the ground elsewhere |
| Enchanted fireplace and refrigeration | Regulate a real heat flow. The cold box rejects heat into the room or outdoors |
| Assisted sailing vessel | Trim against changed local air and water. Helm, sail plan and heel still matter |
| Workshop crane with levitating hook | Keep reach, reactions, inertia and a safe resting point |
| Floating freight platform over a gorge | Check payload, route clearance, landing supports and reserve for a controlled descent |
| Observatory | Use synchronized probes to locate disturbances across the valley with uncertainty |
| Rechargeable glider | Carry the actual mass of a core and use bounded airflow assistance. Compare glide and recharge costs |
| Magical railway | Build track, supply sections, brakes and stops. Test a supply gap on a slope |

## The traveling home

Build a wooden hull with mechanical control surfaces, fabric sails, distributed Aether lift assemblies, electrical navigation equipment, wind propulsion, a functioning rudder and a cabin two people can walk around in. Start tethered. Move cargo and a passenger across the deck. Trim the lift stations to balance the resulting moment. A rudder needs relative flow. A sail reacts to the same air as a nearby glider.

Demonstrate an uneven lift supply, gust, controlled descent, mooring and return to the same berth. Keep occupants, loose equipment and fitted furniture in the vessel’s frame through save and rejoin. If safe mobile interiors or recovery cannot be supported yet, record the moored prototype separately. This is a long-term Artifice experiment, with no new vehicle release implied.
