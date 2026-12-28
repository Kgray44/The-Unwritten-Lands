# Aether Resonance · Where the charge goes

[Project Aether](README.md) · [First Light](First-Light.md) · [Field tests](Qualification.md) · **Design · 27 December 2026 · Playtests NOT RUN**

Aether is a fictional field. Its coupling to matter is an authored law of a world. Once a converter supplies heat, work or electricity, the receiving simulation owns the result. Keep the name distinct from [acoustics](../Resonance/README.md).

## Measuring the field

| Property | Proposed representation | What the player can observe |
| --- | --- | --- |
| Concentration | Available energy density in J/m³ across a defined sampled volume | A probe reading rises near a vein. Adjacent collectors can compete |
| Capacity | Usable storage limit in J for this core and condition | A larger reservoir can run a lantern longer |
| Conductivity | Material coefficient calibrated against a reference path and resonance band | Compare equal windings at the same drive and temperature |
| Resistance | Effective loss under load for a specified path, measured by input and output power | A damaged joint warms and delivers less |
| Resonance | Preferred frequency in Hz, bandwidth and normalized coupling curve | Sweep a signal and watch a peak broaden or split |
| Stability | Bounded operating margin relative to the tested envelope | The tone roughens and a gauge marks the onset of limiting |
| Flux | Signed energy crossing a port per second in W, or W/m² when reporting area density | A full core can still lack the power to lift a beam |
| Saturation | Fraction of safe local storage or throughput, explicitly labeled | Charging tapers near the limit. Excess is refused or routed to a rated sink |
| Conversion efficiency | Delivered energy fraction at the current load | Compare useful work and heat at the same input |
| Dissipation | Leakage in W or a calibrated decay time in seconds | Compare the same crystal before and after storage |

Use [Keystone](../Keystone/README.md) reference conditions and revisioned fictional curves. Never infer electrical ohms from a decorative copper mesh. Capacity, rate and tuning are separate. Frequency is a property of the modeled signal, independent of speaker volume. Display a confidence range when measurements are incomplete.

## One interval

1. Sample the source region, clock interval, rule revision, condition, contact and load requests. Integrate density over accessible volume once. Shared cells settle all collectors together. Log incoming replenishment, outflow and depletion. Streaming a cell in cannot refill it.
2. Reserve up to available charge, input power times duration, safe path throughput and permitted demand. Match the focus to the receiving port. Distinguish refused input from consumed losses.
3. Resolve recipients together under [Equilibrium](../Equilibrium/README.md). Return rejected reservations. Route actual conversion loss to supported sinks exactly once. If a sink cannot accept it, reduce the transfer before settlement.
4. Store ending energy, delivered work, loss destinations, external sources, residual and limiting cause with one transaction ID. For any fixed boundary, opening storage plus imports equals closing storage plus exports plus explicitly modeled sinks within Equilibrium tolerances. Internal exchanges cancel. Never book heat twice.
5. Warn through touch, sound, shape and inspection. Reduce output smoothly before overload. Optional instability can vent into a permitted sink with clear warning. Protect neighboring property and provide a safe stop. A shortfall should usually dim a light or lower a load.

A sustained force can draw holding power even at zero displacement. Track that cost separately from mechanical work. Close momentum through an anchor, the field or another modeled body. A cooler exports heat. A shield takes an impulse. A recirculating converter can never recharge itself from its own output.

## A core on the bench

Use **1 display unit = 1 kJ** for this example. A full 500-unit staff stores 500,000 J. A 70% converter can export 350,000 J and must account for 150,000 J of losses. These are three separate uses of the same initial charge.

| Single ideal load | Calculation | Upper bound |
| --- | --- | --- |
| Raise 100 kg at 9.81 m/s² | 350,000 / (100 × 9.81) | 356.8 m, about 357 m |
| Heat 1 L of liquid water, approximated as 1 kg | 350,000 / (1 × 4,184) | 83.7 °C rise, about 84 °C, starting cool enough to remain liquid |
| Power a 100 W load | 350,000 / 100 | 3,500 s, or 58 min 20 s |

A 100 W useful load requires about 143 W input at this efficiency. Try it on a 120 W input port. At most 84 W is useful even at full charge. Show the limiting port, then replace it and repeat. Real output in play also depends on force, range, secondary losses and conditions.

## The magical oscilloscope

Connect two calibrated probes across a winding. View synchronized input, output, phase, peak, energy over the selected window and clipped samples. Change the time base, trigger on a falling edge and compare a loose contact with a mistuned focus. Provide text summaries and a freeze control. The instrument reads accepted samples. Moving its cursor never advances the world. Preserve an ordinary lamp and a simple charge mark for everyone who leaves the scope at home.
