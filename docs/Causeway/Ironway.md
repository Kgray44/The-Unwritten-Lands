# CW05 · Ironway

[Causeway](README.md) · [Crossings](Span.md) · [Cable machinery](Ascension.md) · [Freight](Enterprise.md)

## Begin with one useful wagon

Explore wooden minecart track, hand-pushed carts, gravity wagons, cable-hauled inclines, horse-drawn or mechanically hauled wagons, steam locomotives, electric locomotives and automated freight. This is a range of choices. A hand cart remains useful inside a large station. Animal haulage depends on an actual supported animal and harness. Steam needs finite fuel, water and modeled power. Electric traction needs a supply or stored energy.

Set gauge, rail section, sleeper spacing, ballast and loading envelope. Lay straights, transitions and curves with grade, vertical radius, cant or superelevation and clearance. Preview wheel compatibility, axle load, coupler angle, overhang, braking distance and tunnel roof. Plan switches, junctions, crossings, bridges, mountain tunnels, turntables, sidings, stations, freight terminals, buffer stops, service pits and maintenance facilities. Changing gauge under an occupied vehicle requires an explicit transfer or compatible equipment.

## Pull the grade

Use wheel torque and adhesion together. For a simplified powered axle group in forward traction, **F = min(T G η / r, μ N)**, where T is available input torque in N·m, G reduction, η drivetrain efficiency, r driven wheel radius in metres, μ available adhesion and N driven normal load in newtons. Include the torque-speed curve and finite source power. Excess demand can induce slip. For coasting, reversing, braking and power recovery use signed effort and the corresponding efficiency direction. Do not divide by speed at rest.

A grade fraction s is rise divided by horizontal run. Uphill resistance is **m g sin(arctan s)**. For 10,000 kg at 9.81 m/s², before rolling, curves, drag or acceleration, the test values are as follows.

| Grade | Resistance rounded to newtons |
| ---: | ---: |
| 1% | 981 |
| 3% | 2,942 |
| 5% | 4,899 |
| 10% | 9,761 |

On a 5% grade with 4,500 N at the rail, the train cannot sustain its climb even before other losses. A player could take a longer contour, bore a tunnel, build an incline, reduce the payload or improve traction and power. Compare with a restart from rest on wet rail. For a long train on a crest, sum each vehicle's local grade and coupler loads.

## The ore incline

Two carts share a summit drum and cable. Send loaded ore down while pulling the empty cart back to the mine. Equal tare masses exchange heights. Include inertia of both vehicles, rotating parts, changing line weight and losses where modeled. Counterweights, reduction gears, a centrifugal governor, service brakes, independent emergency catches, a generator and automatic loading can all be inspectable components.

For a net descending difference of **1,000 kg over 100 m**, the gravitational budget is **981,000 J = 272.5 Wh**. At 70% overall delivered efficiency, at most 190.75 Wh reaches the receiver under that assumption. Record load travel, stored kinetic energy, shaft work, electrical delivery, heat and losses. Never count generator braking as an additional independent source. When a battery fills, control must reduce descent or transfer braking to a supported dissipative device. Empty both cars and the system cannot keep generating at equal endpoints.

## Running the line

Reserve a continuous path through turnouts and crossings to a safe stopping limit. Detect the last axle leaving before releasing a block. A route cannot turn a switch under wheels. Use actual train length and mass, downhill braking and wet adhesion to set approach speed. Allow hand signals, a local lever frame or Ingenuity interlocking with readback. A missing detection input restricts movement. Crew may stop, inspect and obtain a safe manual release after clearance.

Show rod and wheel motion, slipping, coupler slack, exhaust where powered by steam, appropriate motor sound, joint rhythm, headlamps, tunnel reverb and a distant whistle tied to position and speed. Support riding, driving, loading and watching from a hill. Keep first-person horizons comfortable.

**Proof.** Push a cart through a turnout, stop before an occupied block, reverse and unload. Run dry and wet grade trials. Save an incline while braking, unload both ends from view and reconcile the energy and cargo once on return. Extend to a long consist, a failed signal, a blocked terminal, a second train waiting in a passing siding and a bridge requested by a vessel.
