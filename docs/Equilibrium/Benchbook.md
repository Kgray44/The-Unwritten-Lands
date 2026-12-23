# Equilibrium benchbook · Follow a litre, a joule and a kilogram

[Engineering contract](README.md) · [Daedalus](../Daedalus/README.md) · [First snow](../Stories.md)

These are reproducible design examples. All gameplay tests are **NOT RUN**. Keep the input values, time interval, simplifications and expected answer beside the trace in every implementation. Numbers below use SI unless labeled.

## B01 · The lamp and the saw

Use water density 1,000 kg/m³, gravity 9.81 m/s², net head 10 m and steady accepted flow 0.050 m³/s for 60 s. Start with an idealized externally maintained head. The device sees the net head after any upstream pipe losses. A separate finite tank trial must update changing head.

$$
P_h=\rho gQH, \qquad P_e=P_h\eta_t\eta_g\eta_e
$$

| Boundary | Power received | Useful output | Other paths | Output in 60 s |
|---|---:|---:|---:|---:|
| Turbine, 80% | 4,905 W | 3,924 W | 981 W | 235,440 J |
| Gearbox, 95% | 3,924 W | 3,727.8 W | 196.2 W | 223,668 J |
| Generator, 90% | 3,727.8 W | 3,355.02 W | 372.78 W | 201,301.2 J |

3 m³ or 3,000 kg passes the turbine. Input is 294,300 J. Other paths sum to 92,998.8 J. Net efficiency is 68.4%. At steady speed and with no other stores the energy residual is zero to the example precision. Do not assume all 981 W heats the room. Some may leave with the tailwater.

A 100 W lamp and 3,300 W saw request 3,400 W. The shortfall is 44.98 W. Give the lamp first priority and cap the saw at 3,255.02 W, or draw the missing 2,698.8 J over one minute from ideal available storage. A voltage-dependent lamp can dim under a different circuit policy. Never script flicker when a regulated supply holds its voltage.

**Alignment trial.** For this independent comparison, supply a load that can accept all generated power. Change gearbox efficiency to 82% at the same accepted power and operating point. Generator output falls to 2,895.912 W. Restoring alignment recovers 459.108 W. Report the actual solved load before attributing any difference to efficiency.

**Faults.** Set flow to zero, disconnect the shaft, reverse the head, dry the intake, block the tailrace, remove the load, oversubscribe a shared reach and connect a second turbine in series. Account for remaining head downstream. No full-head credit twice. A stationary shaft may hold torque at zero mechanical power.

## B02 · Warm hands, one heat source

If the generator's 372.78 W of losses are assigned to thermal paths and a jacket recovers 40%, it routes 149.112 W into a heating loop. The remaining 223.668 W goes elsewhere. At constant conditions for 600 s the loop receives 89,467.2 J. For an illustrative insulated 10 kg water store with specified heat capacity 4,184 J/(kg·K), the rise is about 2.138 K.

$$
\Delta T=\frac{E}{m c_p}
$$

Add pump draw as a separate load. With a saturated store or closed valve, redirect or stop heat transfer using the supported model. A sound cue or steam effect cannot remove energy. If sound energy is explicitly modeled, subtract that share before heat allocation. Check ambient exchange, zero store mass, phase-change limit and a disconnected heat sink.

## B03 · The exceptionally disappointing perpetual motion machine

Apply a fixed 100 W draw to a battery for 60 s, 90% motor efficiency, 95% gearbox efficiency and 90% generator efficiency. Specify ideal battery terminal conversion, no external supply and constant steady speed. The motor produces 90 W, the gearbox delivers 85.5 W and the generator returns 76.95 W. Losses total 23.05 W. A 10,000 J starting store ends at 8,617 J. This is an ideal controlled recirculation fixture. An actual connected circuit must solve voltage, current, back EMF, startup, storage limits and conversion separately.

A 24 V supply delivering 4 A for 15 s transfers 60 C through a section and 1,440 J to a compatible DC load. Check current continuity at a junction with 1 A and 3 A branches. Open the return path. In the steady circuit current must cease. A capacitor, if modeled, can still transfer a finite transient. Never substitute ampere-hours for watt-hours without the associated voltage history.

## B04 · The winch that holds still

An input shaft at 600 RPM has angular speed 20π rad/s. At 10 N·m it supplies about 628.319 W. A 5:1 reduction at 90% efficiency gives 120 RPM, 45 N·m and about 565.487 W at the output. On a 0.10 m effective drum the ideal single-line pull is 450 N at about 1.257 m/s. Verify force times line speed against torque times angular velocity. Recompute as wraps increase drum radius.

At zero speed a brake can hold a load with zero shaft work. A motor can still heat while stalled. Lower the load, reverse the sign of shaft power and trace braking or regeneration. A 2 kg·m² flywheel spinning at 10 rad/s holds 100 J and 20 kg·m²/s. A constant net braking torque of 5 N·m for 4 s removes that angular momentum and brings it to rest. Split the step at rest so a passive brake cannot accelerate it backwards.

## B05 · The cart and the passenger

A 100 kg cart moving at 2 m/s takes on a 20 kg parcel initially at zero horizontal speed. Ignore external horizontal impulse and rotation during this short perfectly inelastic capture. Momentum remains 200 kg·m/s. The common speed is 5/3 m/s. Kinetic energy falls from 200 J to 166⅔ J. Route the missing 33⅓ J to deformation and dissipation. Repeat with a moving parcel, an offset load and a braked wheel. Include reaction impulse and angular momentum about one fixed origin in those variants. A cart attached to the ground does not conserve cart momentum in isolation.

## B06 · The last shaving

10 kg of stock becomes a 6.5 kg gear, 2 kg shaft, 1.2 kg recoverable chips and 0.3 kg exported process waste. Recycle the chips with an illustrative 90% recovery. Credit 1.08 kg to new stock and 0.12 kg to residue while debiting all 1.2 kg of chips. Book remelting energy separately. Replaying the job after disconnect must not remint chips. Test excavation with loose versus compacted density, a wet log drying, evaporation into an external reservoir, [Tailor's cut plan](../Tailor/README.md) and demolition returning only surviving material.

## B07 · The last litre

Feed a turbine from 0.12 m³ of available water at 0.05 m³/s with no replenishment. Maintain the illustrative fixed net head until empty. A three-second request must stop at 2.4 s. Maximum hydraulic energy is 11,772 J. Compare one large interval, small substeps and an interrupted save at 2.39 s. All three must agree on empty time, mass moved and accepted work. In a variable-head reservoir, integrate the changing head. The constant-head answer is only a bound if head cannot increase.

For a pump and turbine on the same loop, include pump input and reservoir height change. For wind devices, distinguish incident velocity and affected flow. An independent-flow estimate cannot justify summing several rotors that share the same stream. A glider turning in still air trades speed, height and drag. If total mechanical energy increases, locate a modeled input such as an updraft, launch work or an explicitly assisted rule.

## B08 · Break it on purpose

| Inject | Expected behavior |
|---|---|
| Duplicate receiver posting, missing debit or stale graph revision | Reject the transaction. Identify the first inconsistent port and keep the previous state |
| Litres interpreted as m³, RPM as rad/s, absolute pressure mixed with gauge | Reject at the adapter or expose a failing reference case with units and datum |
| Plus one joule at a motor and minus one at a lamp | Local residuals fail even if the global sum vanishes |
| NaN, infinite inertia, negative stock, zero step, impossible efficiency | Return typed invalid or unsupported status. Never propagate a broken value into a save |
| Coupled solver fails to converge | Retry within bounds, isolate and record the failure, avoid a false steady reading |
| Cut power during commit or send a command twice | Recover one complete state. Compare stock, stores, transfer IDs and watermark |
| Remote machine crosses a full output bin during sleep | Stop or divert at the actual event. Compare active, analytical and reloaded results |
| Change display units, camera, frame cap, spectator count or proximity | Same accepted totals. Log any divergence with first differing tick |

## Evidence to keep

Record revision, run ID, source class, scenario, model limits, units, reference frames, graph revision, initial state, forcing samples, solver steps, tolerance rationale, expected and observed values, residuals, elapsed time, memory, final state and unresolved differences. Export an inspectable trace with headers for tick, interval, transfer, source, sink, quantity, unit, requested, accepted, store before, store after and reason. Compare analytical, portable, native, packaged and network evidence separately. A fixture cannot certify a live river.
