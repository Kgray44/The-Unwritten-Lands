# CW09 · Lifelines

[Causeway](README.md) · [Ingenuity](../41-INGENUITY.md) · [Physical assembly](../45-PHYSICAL-ENGINEERING.md) · [Hydropower](Waterway.md)

## A service route through the valley

Follow a pole line down from the dam. At the substation, branch to the railway and workshop, then take a buried conduit under the village road. Leave a service corridor beside the water main. Stand at a cabinet and trace one lamp back to the generator. The same route should be readable from the lantern, the fieldbook diagram or an instrument at the power plant.

Causeway maintains the corridor, rights of access, clearances, demand locations, service priorities, connections between sites and operating history. Ingenuity supplies individual components, network equations, controls and measured values. A line drawn on the map generates a proposal for inspectable parts. Only a connected, solved path can provide service.

| Network | Components and uses | A failure the player can investigate |
| --- | --- | --- |
| Electrical | Generators, renewables, battery banks, poles, insulators, overhead conductors, buried conduits, transformers, substations, distribution panels, breakers, switchgear, metering and junction boxes | A motor starts slowly at the far end of the line. |
| Fresh water | Intakes, pipes, pumps, storage, towers, valves, taps, gardens and workshops | High demand empties the tower faster than the pump can refill it. |
| Pressurized water | Fire suppression, hydraulic equipment, regulated branches and relief paths | A simultaneous demand reduces available pressure. |
| Drainage | Inlets, culverts, buried drains, sumps, pumps and verified outfalls | A submerged outlet backs water into a low street. |
| Steam | A heat source, boiler, distribution, engines, process heat and condensate return | Heat loss reduces useful delivery at a distant machine. |
| Compressed air | Compressor, receiver, hoses, isolation valves and pneumatic tools | A leak drains stored air while the compressor is off. |
| Mechanical | Shafts, bearings, belts, universal joints, clutches and remote line drives | A jam increases upstream torque and trips a coupling. |
| Communications | Telegraphs, signal wires, relays, bell codes, remote controls and feedback | A command arrives but the actuator never confirms movement. |
| District heating | Heat exchanger, circulating pump, insulated supply and return, building loads | A cold branch starves when another branch opens. |

Keep domains distinct. A signal carries information, a pressure port exchanges fluid and a shaft carries torque and speed. Couple them through an actual device. Support losses, finite buffers, backflow and compatible fittings. Shared pump flow cannot also count as free river power. Mark unsupported networks as planned options until their owners supply a working model.

## Two kilometres to the workshop

A hydro plant supplies a distant workshop. Watch the lights and motor during startup. Place a meter at the source and the load, log current and voltage against the same world time and trace the drop to a long feeder.

For a simple two-wire DC fixture with each conductor 2 km long, an assumed 0.002 Ω/m gives **8 Ω round trip**. At a specified 5 A, the drop is **40 V** and line loss **200 W**. At 10 A, the drop is 80 V and loss 800 W. These are fixed-current comparisons. Solve source regulation, actual starting current, motor torque, protection and voltage together for the live case. An AC transformer requires compatible AC equipment. DC voltage conversion requires a suitable converter.

Give the player several credible interventions. Increase conductor area, raise transmission voltage with supported conversion at each end, supply a local battery, limit starting current while checking available starting torque, distribute generation or move the source closer. Compare delivered work, starting time and losses before and after. A buffered start must actually draw down stored energy.

## See, measure and control

Pair point-of-use gauges, switches and meters with the [Instrumentation and Control proposal](https://github.com/Kgray44/The-Unwritten-Lands/pull/110). Distinguish command, measured response, sample age and quality. Examples include pressure at a remote hydrant, a river gauge upstream of a lock, an anemometer on a tower and a current relay inhibiting a second crane. Use hysteresis and a restart delay where needed. Allow local manual control subject to the same permissions and interlocks. A disconnected sensor reports unknown, never a reassuring zero.

Separate critical holds, passenger recovery and essential drainage from discretionary production. Show which services will be shed before opening a switch. Keep loaded mechanisms physically supported during an outage. A backup supply has a finite duration and a visible recharge cost.

**Proof.** Trace a feeder through a junction to two loads. Demonstrate the voltage drop, a protection event, selective isolation and restoration. Break a signal without cutting supply. Reopen with the source region unloaded and reconcile source, delivered work, losses and stored energy. Test pressure and heat separately before claiming either network.
